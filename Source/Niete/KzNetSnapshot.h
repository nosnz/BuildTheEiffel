#pragma once
#include "CoreMinimal.h"
#include "Misc/Base64.h"
#include "Misc/Compression.h"
#include "Misc/Crc.h"
// Replicated FString was previously a full NIETE save in UTF-16 whenever a deep
// mine contains non-ASCII terrain chars. A 4096-span mine can exceed UE's 64 KiB
// reassembled partial-bunch limit. Use bounded, lossless compressed UTF-8 ASCII.
namespace KzNetSnapshot
{
    constexpr int32 MaxPlain=256*1024, MaxWire=48*1024;
    inline bool Encode(const FString& Text,FString& Out)
    {
        Out.Reset();
        if(Text.IsEmpty() || Text.Len()>MaxPlain) return false;
        const FTCHARToUTF8 Utf(*Text);
        const int64 Size=Utf.Length();
        int64 Bound=0;
        if(Size<=0||Size>MaxPlain||!FCompression::CompressMemoryBound(NAME_Zlib,Bound,Size)||Bound<=0||Bound>2*MaxPlain)return false;
        TArray<uint8> Packed;Packed.SetNumUninitialized((int32)Bound);
        int64 Bytes=Bound;
        if(!FCompression::CompressMemory(NAME_Zlib,Packed.GetData(),Bytes,Utf.Get(),Size)||Bytes<=0||Bytes>Bound)return false;
        const uint32 Crc=FCrc::MemCrc32(Packed.GetData(),(int32)Bytes,(uint32)Size);
        FString Wire=FString::Printf(TEXT("KZ1:%d:%u:"),(int32)Size,Crc)+FBase64::Encode(Packed.GetData(),(uint32)Bytes);
        if(Wire.Len()>MaxWire)return false;
        Out=MoveTemp(Wire);return true;
    }
    inline bool Decode(const FString& Wire,FString& Out)
    {
        Out.Reset();
        // Accept previous raw payloads only within a bounded size, for diagnostics.
        if(Wire.StartsWith(TEXT("NIETE 1\n")) && Wire.Len()<=MaxPlain){Out=Wire;return true;}
        if(Wire.Len()>MaxWire||!Wire.StartsWith(TEXT("KZ1:")))return false;
        int32 End=INDEX_NONE;const FString Rest=Wire.Mid(4);
        if(!Rest.FindChar(TEXT(':'),End)||End<1||End>6)return false;
        const FString Count=Rest.Left(End);
        for(TCHAR Ch:Count)if(Ch<'0'||Ch>'9')return false;
        const int32 Size=FCString::Atoi(*Count);
        if(Size<=0||Size>MaxPlain)return false;
        const FString Tail=Rest.Mid(End+1);int32 Sep=INDEX_NONE;
        if(!Tail.FindChar(TEXT(':'),Sep)||Sep<1||Sep>10)return false;
        const FString Digest=Tail.Left(Sep);
        for(TCHAR Ch:Digest)if(Ch<'0'||Ch>'9')return false;
        const uint64 Expected=FCString::Strtoui64(*Digest,nullptr,10);
        TArray<uint8> Packed;
        // Check the compressed payload and declared size BEFORE decompression.
        if(Expected>MAX_uint32||!FBase64::Decode(Tail.Mid(Sep+1),Packed)||Packed.IsEmpty()||FCrc::MemCrc32(Packed.GetData(),Packed.Num(),(uint32)Size)!=(uint32)Expected)return false;
        TArray<uint8> Text;Text.SetNumUninitialized(Size);
        if(!FCompression::UncompressMemory(NAME_Zlib,Text.GetData(),Size,Packed.GetData(),Packed.Num()))return false;
        if(Text.Contains(0))return false;
        const FUTF8ToTCHAR Utf(reinterpret_cast<const UTF8CHAR*>(Text.GetData()),Size);
        FString Result(Utf.Length(),Utf.Get());
        // Require an exact UTF-8 round trip; corrupt text is not a game state.
        const FTCHARToUTF8 Check(*Result);
        if(Check.Length()!=Size||FMemory::Memcmp(Check.Get(),Text.GetData(),Size)!=0||!Result.StartsWith(TEXT("NIETE 1\n")))return false;
        Out=MoveTemp(Result);return true;
    }
}
