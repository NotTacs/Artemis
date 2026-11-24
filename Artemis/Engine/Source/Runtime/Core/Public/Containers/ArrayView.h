#pragma once
#include "CoreMinimal.h"

template<typename InElementType, typename InSizeType = int32>
class TArrayView
{
public:
	using ElementType = InElementType;
	using SizeType = InSizeType;

	TArrayView()
		: DataPtr(nullptr)
		, ArrayNum(0)
	{
	}

	template<typename OtherElementType, typename = std::enable_if_t<std::is_convertible_v<OtherElementType(*)[], ElementType(*)[]>>>
	TArrayView(OtherElementType* InData, SizeType InCount)
		: DataPtr(InData)
		, ArrayNum(InCount)
	{
	}

	template<typename OtherElementType, typename OtherAllocator, typename = std::enable_if_t<std::is_convertible_v<OtherElementType(*)[], ElementType(*)[]>>>
	TArrayView(TArray<OtherElementType, OtherAllocator>& Other)
		: DataPtr(Other.GetData())
		, ArrayNum(Other.Num())
	{
	}

	template<typename OtherElementType, typename OtherAllocator, typename = std::enable_if_t<std::is_convertible_v<const OtherElementType(*)[], ElementType(*)[]>>>
	TArrayView(const TArray<OtherElementType, OtherAllocator>& Other)
		: DataPtr(Other.GetData())
		, ArrayNum(Other.Num())
	{
	}

	template<typename OtherElementType, size_t N, typename = std::enable_if_t<std::is_convertible_v<OtherElementType(*)[], ElementType(*)[]>>>
	TArrayView(OtherElementType(&InArray)[N])
		: DataPtr(InArray)
		, ArrayNum(static_cast<SizeType>(N))
	{
	}

	template<typename OtherElementType, typename OtherSizeType, typename = std::enable_if_t<std::is_convertible_v<OtherElementType(*)[], ElementType(*)[]>>>
	TArrayView(const TArrayView<OtherElementType, OtherSizeType>& Other)
		: DataPtr(Other.GetData())
		, ArrayNum(static_cast<SizeType>(Other.Num()))
	{
	}

	FORCEINLINE ElementType* GetData() const
	{
		return DataPtr;
	}

	FORCEINLINE static constexpr size_t GetTypeSize()
	{
		return sizeof(ElementType);
	}

	FORCEINLINE SizeType Num() const
	{
		return ArrayNum;
	}

	FORCEINLINE bool IsEmpty() const
	{
		return ArrayNum == 0;
	}

	FORCEINLINE bool IsValidIndex(SizeType Index) const
	{
		return (Index >= 0) && (Index < ArrayNum);
	}

	FORCEINLINE ElementType& operator[](SizeType Index) const
	{
		return DataPtr[Index];
	}

	FORCEINLINE ElementType& Last(SizeType IndexFromTheEnd = 0) const
	{
		return DataPtr[ArrayNum - IndexFromTheEnd - 1];
	}

	FORCEINLINE TArrayView Slice(SizeType Index, SizeType InNum) const
	{
		return TArrayView(DataPtr + Index, InNum);
	}

	FORCEINLINE ElementType* begin() const
	{
		return DataPtr;
	}

	FORCEINLINE ElementType* end() const
	{
		return DataPtr + ArrayNum;
	}

private:
	ElementType* DataPtr;
	SizeType ArrayNum;
};

template<typename ElementType>
FORCEINLINE TArrayView<ElementType> MakeArrayView(ElementType* Pointer, int32 Size)
{
	return TArrayView<ElementType>(Pointer, Size);
}

template<typename ElementType, typename Allocator>
FORCEINLINE TArrayView<ElementType> MakeArrayView(TArray<ElementType, Allocator>& Other)
{
	return TArrayView<ElementType>(Other);
}

template<typename ElementType, typename Allocator>
FORCEINLINE TArrayView<const ElementType> MakeArrayView(const TArray<ElementType, Allocator>& Other)
{
	return TArrayView<const ElementType>(Other);
}

template<typename ElementType, size_t N>
FORCEINLINE TArrayView<ElementType> MakeArrayView(ElementType(&Array)[N])
{
	return TArrayView<ElementType>(Array);
}
