#include "pch.h"
#include "../../Public/Misc/CommandLine.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"

const wchar_t* FCommandLine::Get()
{
#if CREATIVE
	static auto cmdLine = std::wstring(Originals::Get()) + L" -server -McpRegion=NAE -EnableMMS -OverrideMap=/Game/Creative/Maps/Creative_NoApollo_Terrain -AllowAllPlaylistsInShipping";
	return cmdLine.c_str();
#else
	static auto cmdLine = std::wstring(Originals::Get()) + L" -server -McpRegion=NAE -EnableMMS -OverrideMap=/Game/Athena/Artemis/Maps/Artemis_Terrain -AllowAllPlaylistsInShipping";
	return cmdLine.c_str();
#endif
}

void FCommandLine::LoadModule()
{
	FMemoryLibrary::DetourHook(0xb71d9c, FCommandLine::Get, Originals::Get);
}