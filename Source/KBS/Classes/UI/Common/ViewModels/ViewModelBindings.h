#pragma once

#include "CoreMinimal.h"
#include "MVVMViewModelBase.h"

// Owns a widget's ViewModel field subscriptions. Bind runs the handler once for the initial sync;
// call Reset in NativeDestruct (also runs on destruction).
class FViewModelBindings : public FNoncopyable
{
public:
	~FViewModelBindings() { Reset(); }

	template <typename TOwner>
	void Bind(UMVVMViewModelBase* ViewModel, const UE::FieldNotification::FFieldId FieldId, TOwner* Owner, void (TOwner::*Handler)())
	{
		checkf(ViewModel, TEXT("FViewModelBindings::Bind: ViewModel is null"));
		checkf(Owner, TEXT("FViewModelBindings::Bind: Owner is null"));

		const FDelegateHandle Handle = ViewModel->AddFieldValueChangedDelegate(FieldId,
			INotifyFieldValueChanged::FFieldValueChangedDelegate::CreateWeakLambda(Owner,
				[Owner, Handler](UObject*, UE::FieldNotification::FFieldId) { (Owner->*Handler)(); }));
		Entries.Add({ViewModel, FieldId, Handle});

		(Owner->*Handler)();
	}

	void Reset()
	{
		for (const FEntry& Entry : Entries)
		{
			if (UMVVMViewModelBase* ViewModel = Entry.ViewModel.Get())
			{
				ViewModel->RemoveFieldValueChangedDelegate(Entry.FieldId, Entry.Handle);
			}
		}
		Entries.Reset();
	}

private:
	struct FEntry
	{
		TWeakObjectPtr<UMVVMViewModelBase> ViewModel;
		UE::FieldNotification::FFieldId FieldId;
		FDelegateHandle Handle;
	};

	TArray<FEntry> Entries;
};
