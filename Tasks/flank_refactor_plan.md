# KBS: рефактор механики флангов

## Цель
Флангующий юнит (`FlankDelay > 0`) больше не теряет ход целиком. Каждая способность проходит фланговый гейт: по умолчанию отказ, разрешённые способности доступны. Melee (`ETargetingStrategy::Closest`) запрещён в обе стороны: по флангующему и от флангующего. Исключений для melee нет.

## Правила для агента
- Сначала grep по `Source/`: `CanAct`, `CanMove`, `CanUseSpellbook`, `CanUseNonBasicAbilities`, `OwnerCanAct`, `CanExecute`, `FlankDelay`, `IsFlankDelayed`, `TeleportUnit`, `SelectWeaponForTarget`. План составлен по поиску, не по полному grep: если код расходится с планом, сообщи.
- Шаги по порядку, после каждого проект собирается. До шага 5 флангующий по-прежнему пропускает ход.
- Стиль и архитектуру не менять, лишнего не рефакторить.
- `.uasset` и Blueprints не редактировать: найденные там зависимости перечислить в отчёте.

## Шаги

### 1. Баг задержки (`TacGridMovementService::MoveUnit`)
- `GetFlankDelay(CurrentPos)`: задержка зависит от клетки, ИЗ которой идёт юнит (решено 2026-12-11). Задержка заднего фланга только при entrance → rear; ground → rear (только с клетки рядом со входом), ground → entrance и rear → entrance дают задержку входа.
- Перемещение на нефланговую клетку сбрасывает `FlankDelay` в 0.
- Перемещение ground → flank выставляет задержку новой клетки, в том числе 0.
- `TeleportUnit`: добавить такой же сброс при уходе с фланга. Установку задержки там не добавлять, если её нет.

### 2. Гейт способностей
- `UUnitAbilityDefinition`: `bool bUsableWhileFlanking = false` (`EditAnywhere`, `BlueprintReadOnly`).
- `UUnitAbility`: `virtual bool IsUsableWhileFlanking() const`, по умолчанию возвращает `Config && Config->bUsableWhileFlanking`.
- `UUnitAbility`: `bool PassesFlankGate() const` = не флангует ИЛИ `IsUsableWhileFlanking()`.
- `OwnerCanAct()` = `Owner->CanAct() && PassesFlankGate()`.
- `UMovementAbility`: обе перегрузки `CanExecute` дополнительно проверяют `PassesFlankGate()` (они не вызывают `OwnerCanAct`).
- Все прочие активные `CanExecute`, обходящие `OwnerCanAct`, тоже должны проходить гейт.
- Флаг только разрешает: способность остаётся доступной и вне фланга.

### 3. Melee от флангующего (`TacGridTargetingService`)
- `GetClosestEnemyCells`: источник флангует → пустой результат.
- `CanTargetClosestCell`: источник флангует → `false`.
- `HasAnyValidTargets` для `Closest` идёт по полному пути, отдельная правка не нужна.
- Запрет по цели в `AffiliationPredicateFactory` оставить.

### 4. Выбор оружия (`FDamageCalculation::SelectWeaponForTarget`)
- Оружие с `ETargetReach::ClosestEnemies` не подходит, если флангует атакующий или цель.
- Проверить всех вызывающих на `nullptr`. В `UAutoAttackAbility::Execute` вместо `check(Weapon)` возвращать `MakeFail()`; `CanExecute(TargetCell)` не должен пропускать цель без подходящего оружия.

### 5. Переключение статуса
- `FUnitStatusContainer::CanAct()`: убрать `FlankDelay == 0`. Производные `CanMove` и прочие изменятся вместе с ним.
- `UFleeAbility::HandleTurnStarted`: добавить `!IsFlankDelayed()`, чтобы поведение не изменилось.
- Остальные места из grep, полагавшиеся на «флангует = не может действовать», проверить и явно учесть `IsFlankDelayed()`.

### 6. Инвентарь (`UAbilityInventoryComponent`)
- `HasAnyAbilityAvailable`: учитывать `SpellbookAbilities` через `IsAbilityAvailable`.
- `EnsureValidAbility`: выбирать первую **доступную** способность (`IsAbilityAvailable`), порядок прежний. Spellbook добавить последним резервом, иначе при единственном доступном заклинании текущая способность останется пустой или недоступной.
- Если доступных нет, ход завершается, как сейчас.

## Проверка
- Обычный флангующий юнит: нет доступных способностей, ход пропускается.
- Способность с флагом: доступна на фланге и вне его, игрок получает ход.
- Единственная разрешённая способность из spellbook: ход есть, краша нет.
- Разрешённая melee-способность на фланге: целей нет.
- Юнит с melee и ranged: с фланга по соседу бьёт ranged; по соседнему флангующему тоже ranged.
- Разрешённое движение с фланга в центр: задержка сброшена.
- Разные значения entrance/rear: entrance → rear даёт заднюю задержку, остальные ходы на фланг (ground → entrance/rear, rear → entrance) дают входную.
- Pinned, Silenced, Disoriented, TurnBlocked, Fleeing работают как прежде.

## Не менять (отметить в отчёте)
- **Тик в ход перемещения:** `FTurnEndState` вызывает `HandleTurnEnd` сразу после движения, поэтому задержка N даёт N-1 пропущенных ходов. Это дизайн-решение владельца.
- **Wait на фланге:** `HandleTurnEnd` вызывается и после Wait, значит счётчик тикнет дважды за раунд. По умолчанию Wait заблокирован; флаг ему не выставлять.
- **AI:** выбирает только Attack, Move и Wait, специальные фланговые способности не использует.
- **HUD:** новых индикаторов не добавлять.
