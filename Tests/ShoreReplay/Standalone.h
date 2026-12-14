#pragma once
// Minimal engine types for compiling the unmodified clock, ledger, site and
// lesson sources as one native test. Strings in a canonical save are ASCII.
// This does not exercise Unreal's allocator, platform file layer or text codec.
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wincrypt.h>
#include <psapi.h>
#include <algorithm>
#include <array>
#include <cassert>
#include <cctype>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <string>
#include <vector>

#define check(Value) assert(Value)
using TCHAR=char;
using uint8=uint8_t;
using int32=int32_t;
using uint32=uint32_t;
using int64=int64_t;
constexpr int INDEX_NONE=-1;
template<class T> using TSharedPtr=std::shared_ptr<T>;
template<class T> struct TUniquePtr:std::unique_ptr<T>{
    using std::unique_ptr<T>::unique_ptr;
    T* Get() const{return this->get();}
    void Reset(){this->reset();}
};
template<class T,class... A> TUniquePtr<T> MakeUnique(A&&... Args){return TUniquePtr<T>(new T(std::forward<A>(Args)...));}
template<class T> auto MoveTemp(T& Value){return std::move(Value);}
enum class EAllowShrinking {No};
template<class T> struct TArray:std::vector<T>{
    int Num() const{return int(this->size());}
    bool IsEmpty() const{return this->empty();}
    void Reset(int Count=0){this->clear();this->reserve(Count);}
    void SetNumZeroed(int Count){this->resize(Count);}
    void SetNumUninitialized(int Count){this->resize(Count);}
    void Reserve(int Count){this->reserve(Count);}
    auto GetData(){return this->data();}
    auto GetData() const{return this->data();}
    T& Last(){return this->back();}
    void Add(T Item){this->push_back(std::move(Item));}
    void AddDefaulted(){this->emplace_back();}
    T& AddDefaulted_GetRef(){return this->emplace_back();}
    T& Add_GetRef(const T& Item){return this->emplace_back(Item);}
    void RemoveAt(int Index,int Count=1,EAllowShrinking=EAllowShrinking::No){
        this->erase(this->begin()+Index,this->begin()+Index+Count);
    }
    template<class P> void Sort(P Less){std::sort(this->begin(),this->end(),Less);}
    template<class P> const T* FindByPredicate(P Test) const{
        for(const T& Item:*this)if(Test(Item))return &Item;
        return nullptr;
    }
};
template<class T,int Size> struct TChunkedArray:TArray<T>{
    void Empty(){this->clear();}
    void AddElement(const T& Value){this->push_back(Value);}
};
template<class K,class V> struct TMap:std::map<K,V>{
    V& FindOrAdd(K Key){return (*this)[Key];}
    const V* Find(K Key) const{auto It=this->find(Key);return It==this->end()?nullptr:&It->second;}
    void Reset(){this->clear();}
    void Remove(K Key){this->erase(Key);}
};
struct FMemory{
    static constexpr auto Memcpy=std::memcpy;
    static constexpr auto Memcmp=std::memcmp;
};
struct FMath{
    template<class T> static T Min(T A,T B){return std::min(A,B);}
    template<class T> static T Max(T A,T B){return std::max(A,B);}
    template<class T> static T Clamp(T X,T A,T B){return std::clamp(X,A,B);}
    template<class T> static T Square(T A){return A*A;}
    template<class T> static T Lerp(T A,T B,float T0){return A+(B-A)*T0;}
    static int FloorToInt(double A){return int(std::floor(A));}
    static int RoundToInt(double A){return int(std::round(A));}
    static float FindDeltaAngleRadians(float A,float B){return std::remainder(B-A,6.2831853f);}
    static float SmoothStep(float A,float B,float X){const float V=Clamp((X-A)/(B-A),0.f,1.f);return V*V*(3-2*V);}
};
struct FVector{
    static const FVector ZeroVector;
    double X,Y,Z;
    FVector(double A=0,double B=0,double C=0):X(A),Y(B),Z(C){}
};
inline const FVector FVector::ZeroVector{};
using FVector2D=FVector;
struct FLinearColor{
    static const FLinearColor White;
    static FLinearColor MakeFromHSV8(uint8,uint8,uint8){return {};}
};
inline const FLinearColor FLinearColor::White{};

enum class ESearchCase {CaseSensitive};
struct FString:std::string{
    using std::string::string;
    FString(std::string Value):std::string(std::move(Value)){}
    const char* operator*() const{return c_str();}
    bool IsEmpty() const{return empty();}
    int Len() const{return int(size());}
    FString Left(int Count) const{return substr(0,Count);}
    FString Mid(int From,int Count) const{return substr(From,Count);}
    bool Equals(const FString& Other,ESearchCase) const{return *this==Other;}
    bool StartsWith(const FString& Prefix,ESearchCase=ESearchCase::CaseSensitive) const{return compare(0,Prefix.size(),Prefix)==0;}
    bool EndsWith(const FString& Suffix,ESearchCase) const{return size()>=Suffix.size()&&compare(size()-Suffix.size(),Suffix.size(),Suffix)==0;}
    bool IsNumeric() const{return !empty()&&find_first_not_of("0123456789")==npos;}
    bool Split(const FString& Delimiter,FString* Head,FString* Tail) const{
        const auto At=find(Delimiter);
        if(At==npos)return false;
        *Head=substr(0,At);*Tail=substr(At+Delimiter.size());return true;
    }
    int ParseIntoArray(TArray<FString>& Parts,const FString& Delimiter,bool Cull) const{
        Parts.Reset();
        for(size_t From=0;;){
            const size_t To=find(Delimiter,From);
            if(!Cull||(From!=To&&From<size()))Parts.Add(substr(From,To-From));
            if(To==npos)return Parts.Num();
            From=To+Delimiter.size();
        }
    }
    template<class... A> static FString Printf(const char* Format,A... Args){
        FString Result(size_t(std::snprintf(nullptr,0,Format,Args...)),0);
        std::snprintf(Result.data(),Result.size()+1,Format,Args...);
        return Result;
    }
};
namespace FChar{inline bool IsHexDigit(char C){return std::isxdigit(static_cast<unsigned char>(C))!=0;}}
namespace FCString{inline int Atoi(const char* S){return std::atoi(S);}}
template<class T> bool LexTryParseString(T& Out,const char* Text){
    const char* End=Text+std::strlen(Text);
    const auto Result=std::from_chars(Text,End,Out);
    return Result.ec==std::errc{}&&Result.ptr==End;
}
struct FGuid{
    uint32 A=0,B=0,C=0,D=0;
    static FGuid NewGuid(){static uint32 Serial=0;return {++Serial};}
    FString ToString() const{return FString::Printf("%08X",A);}
    bool operator==(FGuid Other) const{return A==Other.A&&B==Other.B&&C==Other.C&&D==Other.D;}
    bool operator!=(FGuid Other) const{return !(*this==Other);}
};
namespace FCommandLine{
    inline FString Flags;
    inline const FString& Get(){return Flags;}
}
namespace FParse{
    inline bool Param(const FString& Line,const FString& Flag){return Line=="-"+Flag;}
}
namespace FCrc{
    inline uint32 StrCrc32(const char* String,uint32 Seed=0){
        static const auto Table=[]{
            std::array<uint32,256> T{};
            for(uint32 I=0;I<256;++I){
                uint32 V=I;
                for(int J=0;J<8;++J)V=(V>>1)^((V&1)?0xedb88320u:0);
                T[I]=V;
            }
            return T;
        }();
        uint32 C=~Seed;
        while(*String){
            C^=uint8(*String++);
            for(int I=0;I<4;++I)C=(C>>8)^Table[C&255];
        }
        return ~C;
    }
}
namespace FBase64{
    inline uint32 GetEncodedDataSize(uint32 Bytes){return (Bytes+2)/3*4;}
    inline FString Encode(const uint8* Data,uint32 Size){
        DWORD N=GetEncodedDataSize(Size)+1;
        FString Result(N,0);
        assert(CryptBinaryToStringA(Data,Size,CRYPT_STRING_BASE64|CRYPT_STRING_NOCRLF,Result.data(),&N));
        Result.resize(N);
        return Result;
    }
}

// Every test run receives its own empty working directory.
namespace FS=std::filesystem;
using FDateTime=FS::file_time_type;
namespace FPaths{
    inline FString ProjectSavedDir(){return "ReplayFixture";}
    inline FString Combine(const FString& A,const FString& B){return A+"/"+B;}
    inline FString GetCleanFilename(const FString& S){return FS::path(*S).filename().string();}
    inline FString ConvertRelativePathToFull(const FString& S){return FS::absolute(*S).string();}
}
namespace FFileHelper{
    enum class EEncodingOptions {ForceUTF8WithoutBOM};
    inline bool SaveStringToFile(const FString& Text,const char* Path,EEncodingOptions){
        std::ofstream File(Path,std::ios::binary);
        File.write(*Text,Text.Len());File.close();return bool(File);
    }
    inline bool LoadFileToString(FString& Text,const char* Path){
        std::ifstream File(Path,std::ios::binary|std::ios::ate);
        if(!File)return false;
        Text.resize(size_t(File.tellg()));File.seekg(0);
        return bool(File.read(Text.data(),Text.Len()));
    }
}
struct IFileManager{
    bool FailMove=false;
    static IFileManager& Get(){static IFileManager Manager;return Manager;}
    void MakeDirectory(const char* Path,bool){FS::create_directories(Path);}
    bool Move(const char* To,const char* From,bool){
        if(FailMove||FS::exists(To))return false;
        FS::rename(From,To);return true;
    }
    void Delete(const char* Path){FS::remove(Path);}
    int64 FileSize(const char* Path){return FS::exists(Path)?int64(FS::file_size(Path)):-1;}
    FDateTime GetTimeStamp(const char* Path){return FS::last_write_time(Path);}
    void FindFiles(TArray<FString>& Leaves,const char* Pattern,bool,bool){
        const auto Folder=FS::path(Pattern).parent_path();
        const auto Mask=FS::path(Pattern).filename().string();
        if(!FS::is_directory(Folder))return;
        for(auto& Entry:FS::directory_iterator(Folder)){
            const FString Leaf=Entry.path().filename().string();
            if(Entry.is_regular_file()&&Leaf.StartsWith(Mask.substr(0,Mask.find('*')))&&Entry.path().extension()==".lumen")
                Leaves.Add(Leaf);
        }
    }
};
