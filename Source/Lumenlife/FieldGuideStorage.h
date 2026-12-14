#pragma once

#include "FieldGuide.h"

namespace LumeGuide::Storage
{
constexpr unsigned MaxManifest = 96 * 1024;
constexpr unsigned MaxRecords = 65536;
constexpr unsigned MaxImage = 3840 * 2160 * 4;
constexpr unsigned MaxSave = 8 * 1024 * 1024;

FId NewId();
FHash Digest(const void* Data, std::size_t Size);
std::string Hex(const FHash& Hash);
std::string Hex(const FId& Id);
bool ParseId(const FPath& File, FId& Id);
bool Directory(const FPath& Path);
EResult ReadFileBytes(const FPath& File, std::size_t Limit, FBytes& Out);
EResult Commit(const FPath& File, const FBytes& Bytes, bool Replace = false);

bool ValidText(const std::string& Text, std::size_t Limit);
bool ValidLens(const FLens& Lens);
bool SameLens(const FLens& A, const FLens& B);
bool SameFrame(const FView& A, const FView& B);
bool ValidImage(int Width, int Height);
bool VerifiedPhoto(const FPath& Root, const FPicture& Image);
bool ValidPage(const FPage& Page);
FBytes EncodePage(FPage& Page);
EResult DecodePage(FBytes& Bytes, FPage& Out);
FBytes EncodeSave(FSave& Save);
EResult DecodeSave(FBytes& Bytes, FSave& Out);
}
