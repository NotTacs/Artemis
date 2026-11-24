// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

enum class EQueueMode
{
	Mpsc,
	Spsc
};

template<typename T, EQueueMode Mode = EQueueMode::Spsc>
class TQueue
{
public:
	using FElementType = T;

	TQueue()
	{
		Head = Tail = NewNode();
	}

	~TQueue()
	{
		while (Tail != nullptr)
		{
			TNode* Node = Tail;
			Tail = Tail->NextNode;

			DeleteNode(Node);
		}
	}

	bool Dequeue(FElementType& OutItem)
	{
		TNode* Popped = Tail->NextNode;

		if (Popped == nullptr)
		{
			return false;
		}

		OutItem = MoveTemp(Popped->Item);

		TNode* OldTail = Tail;
		Tail = Popped;
		Tail->Item = FElementType();
		DeleteNode(OldTail);

		return true;
	}

	void Empty()
	{
		while (Pop());
	}

	bool Enqueue(const FElementType& Item)
	{
		return EnqueueNode(NewNode(Item));
	}

	bool Enqueue(FElementType&& Item)
	{
		return EnqueueNode(NewNode(MoveTemp(Item)));
	}

	bool IsEmpty() const
	{
		return (Tail->NextNode == nullptr);
	}

	bool Peek(FElementType& OutItem) const
	{
		if (Tail->NextNode == nullptr)
		{
			return false;
		}

		OutItem = Tail->NextNode->Item;

		return true;
	}

	FElementType* Peek()
	{
		if (Tail->NextNode == nullptr)
		{
			return nullptr;
		}

		return &Tail->NextNode->Item;
	}

	FORCEINLINE const FElementType* Peek() const
	{
		return const_cast<TQueue*>(this)->Peek();
	}

	bool Pop()
	{
		TNode* Popped = Tail->NextNode;

		if (Popped == nullptr)
		{
			return false;
		}

		TNode* OldTail = Tail;
		Tail = Popped;
		Tail->Item = FElementType();
		DeleteNode(OldTail);

		return true;
	}

private:
	struct TNode
	{
		TNode* volatile NextNode;
		FElementType Item;

		TNode()
			: NextNode(nullptr)
		{ }

		explicit TNode(const FElementType& InItem)
			: NextNode(nullptr)
			, Item(InItem)
		{ }

		explicit TNode(FElementType&& InItem)
			: NextNode(nullptr)
			, Item(MoveTemp(InItem))
		{ }
	};

	template<typename... ArgTypes>
	static TNode* NewNode(ArgTypes&&... Args)
	{
		void* Memory = FMemory::Realloc(nullptr, sizeof(TNode), alignof(TNode));
		return Memory ? new(Memory) TNode(Forward<ArgTypes>(Args)...) : nullptr;
	}

	static void DeleteNode(TNode* Node)
	{
		Node->~TNode();
		FMemory::Free(Node);
	}

	bool EnqueueNode(TNode* Node)
	{
		if (Node == nullptr)
		{
			return false;
		}

		TNode* OldHead;

		if (Mode == EQueueMode::Mpsc)
		{
			OldHead = (TNode*)InterlockedExchangePointer((void* volatile*)&Head, Node);
			InterlockedExchangePointer((void* volatile*)&OldHead->NextNode, Node);
		}
		else
		{
			OldHead = Head;
			Head = Node;
			MemoryBarrier();
			OldHead->NextNode = Node;
		}

		return true;
	}

	alignas(16) TNode* volatile Head;

	TNode* Tail;

private:
	TQueue(const TQueue&) = delete;

	TQueue& operator=(const TQueue&) = delete;
};
