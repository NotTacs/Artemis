#pragma once
#include "CoreMinimal.h"

template<typename ActorType>
class TActorIterator
{
public:
	explicit TActorIterator(const UWorld* InWorld, UClass* InClass = ActorType::StaticClass())
		: World(InWorld), DesiredClass(InClass), Index(-1), CurrentActor(nullptr)
	{
		++(*this);
	}

	TActorIterator& operator++()
	{
		CurrentActor = nullptr;

		if (!World || !DesiredClass)
		{
			return *this;
		}

		const int32 NumObjects = UObject::GObjects->Num();
		while (++Index < NumObjects)
		{
			UObject* Object = UObject::GObjects->GetByIndex(Index);
			if (!Object || !Object->IsA(DesiredClass) || Object->IsDefaultObject() || (Object->Flags & EObjectFlags::ArchetypeObject) || !IsValid(Object))
			{
				continue;
			}

			if (Object->GetWorld() != World)
			{
				continue;
			}

			CurrentActor = static_cast<ActorType*>(Object);
			break;
		}

		return *this;
	}

	ActorType* operator*() const
	{
		return CurrentActor;
	}

	ActorType* operator->() const
	{
		return CurrentActor;
	}

	explicit operator bool() const
	{
		return CurrentActor != nullptr;
	}

	bool operator!() const
	{
		return CurrentActor == nullptr;
	}

private:
	const UWorld* World;
	UClass* DesiredClass;
	int32 Index;
	ActorType* CurrentActor;
};
