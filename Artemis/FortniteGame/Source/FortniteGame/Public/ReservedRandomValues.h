#pragma once

#include "CoreMinimal.h"

struct FReservedRandomValues
{
	TArray<float> RandomValues;
	mutable int32 CurrentIndex = INDEX_NONE;
	int32 NumReservedRandomValues = 0;

public:
	float GetNextFractional() const
	{
		ensure(IsInitialized());

		if (ensure(NumReservedRandomValues > 0))
		{
			if (!ensure(CurrentIndex < NumReservedRandomValues))
			{
				CurrentIndex = 0;
			}

			return RandomValues[CurrentIndex++];
		}

		return 0.0f;
	}

	bool IsInitialized() const
	{
		return CurrentIndex >= 0;
	}

	void SetNumReservedRandomValues(const FRandomStream& RandomStream, int32 InNumReservedRandomValues)
	{
		ensure(!IsInitialized());

		CurrentIndex = 0;
		NumReservedRandomValues = InNumReservedRandomValues;
		RandomValues.SetNum(InNumReservedRandomValues);

		for (int32 ValueIdx = 0; ValueIdx < NumReservedRandomValues; ++ValueIdx)
		{
			RandomValues[ValueIdx] = RandomStream.GetFraction();
		}
	}
};
