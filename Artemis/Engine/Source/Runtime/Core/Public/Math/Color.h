#pragma once
#include "CoreMinimal.h"

enum class EGammaSpace : uint8
{

	Linear,

	Pow22,

	sRGB,
};

FORCEINLINE FLinearColor operator*(float Scalar,const FLinearColor& Color)
{
	return Color.operator*( Scalar );
}

extern CORE_API void ComputeAndFixedColorAndIntensity(const FLinearColor& InLinearColor,FColor& OutColor,float& OutIntensity);

inline FLinearColor FLinearColor::FromSRGBColor(const FColor& Color)
{
		return FLinearColor(Color);
	}

FORCEINLINE FLinearColor FColor::ReinterpretAsLinear() const
{
		return FLinearColor(R / 255.f, G / 255.f, B / 255.f, A / 255.f);
	}

FORCEINLINE FColor FLinearColor::ToFColor(const bool bSRGB) const
{
	if ( bSRGB )
	{
		return ToFColorSRGB();
	}
	else
	{
		return QuantizeRound();
	}
}
