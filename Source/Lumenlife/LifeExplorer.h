#pragma once

#include "CoreMinimal.h"
#include "LifeLedger.h"
#include "LumeFaces.h"
#include "LumeFrame.h"
#include "LumeNames.h"
#include "InputCoreTypes.h"

class SWidget;
class SScrollBox;
struct FButtonStyle;
namespace LumeSiblings {struct FGroup;}
namespace LumeBodies {struct FRecord;}

// Keep the common labels and pressed brush without moving adjacent controls.
const FButtonStyle& ExplorerButtonStyle(bool Selected=false);
TSharedRef<SWidget> ExplorerButton(const FString& Caption,TFunction<void()> Click,bool Selected=false,
    int32 Size=14,FName Tag=NAME_None);

struct FLifeFilter
{
    FString Search;
    int32 Status=0; // All, alive, dead
    int32 Root=0, DescendantOf=0, MinGen=1, MaxGen=MAX_int32;
    int32 Min[5]={},Max[5]={100,100,100,100,100};
    bool bTracked=false;
};

struct FLifePage
{
    FLifeFilter Filter;
    int32 Tick=0, Selected=0, Compare=0, Sort=0, Page=0;
    int32 SiblingPage=0,ChildPage=0,FocusRegion=0;
    int32 ComparisonPage=0;
    bool bSiblings=false,bBodies=false,bBodyMatched=false;
    int32 Pane=0,GraphPane=0; // body sections at large type sizes
    int32 Trait=0, Line=0, ChartPage=0;
    int32 LinePage=0,ChartCursor=-1;
    FString FounderSearch;
    bool bPopulation=false, bLinear=false, bTable=false, bEraSort=false;
    enum class ERelatives : uint8 { Ancestors, Siblings, Children };
    ERelatives Relatives=ERelatives::Children;
    int32 RelativePage=0;
    bool bBeforeEntry=false;
};

// Navigation history keeps logical controls and offsets, never old widget trees.
struct FLifePosition
{
    FName Control;
    int32 Zoom=0;
    float Directory=0.f;
    float Branch=0.f;
    float Card=0.f;
};

struct FLifeVisit
{
    FLifePage Page;
    FLifePosition Position;
};

enum class ELifeAction : uint8 {
    Redraw, Back, Close, Follow, View, Watch, Help, Live, Zoom, Motion, Social, History, Blueprint, Simulate
};

// A presentation snapshot. Rows and Beats only include information through State.Tick.
// The host processes actions on the next stage tick outside the Slate callback.
struct FLifeExplorer
{
    FLifePage State;
    TSharedPtr<LLSocialView> Social;
    TSharedPtr<LLFaceHistory> Faces;
    bool bSocial=false, bHistory=false, bRepeated=false, bReverse=false;
    int32 SocialPeer=0, SocialPane=0;
    const LLFacePair* HistoryFor(int32 Id) const;
    bool SocialKey(FKey Key);
    TArray<FLifeRow> Rows;
    TArray<FLumeBeat> Beats; // oldest first, within replay and at the entry cursor
    TSet<int32> Tracked;
    TArray<FLifeVisit> Stack;
    TSharedPtr<LumeSiblings::FGroup> Siblings;
    TSharedPtr<LumeBodies::FRecord> Bodies;
    bool bShowBodies=false;
    bool bEngineView=false;
    bool bShowGrips=false;
    uint32 Seed=0;
    int32 Zoom=0; // 100%, 150%, 200%
    int32 Entry=0, Oldest=0;
    bool bWild=false, bComplete=true, bReduced=false;
    TWeakPtr<SWidget> SearchBox;
    TWeakPtr<SWidget> PreferredFocus;
    TWeakPtr<SScrollBox> DirectoryScroll;
    TWeakPtr<SScrollBox> BranchScroll;
    TWeakPtr<SScrollBox> CardScroll;
    TFunction<bool(FKey)> HandleKey;
    TFunction<void(ELifeAction,int32)> Request;
    void Send(ELifeAction Action,int32 Value=0) const {if(Request)Request(Action,Value);}
    void Refresh() const {Send(ELifeAction::Redraw);}
    const FLifeRow* Find(int32 Id) const {return Id>0&&Id<=Rows.Num()?&Rows[Id-1]:nullptr;}
    FString Name(int32 Id) const {return LumeName(Id,Seed);}
    FString Label(int32 Id) const {return FString::Printf(TEXT("%s #%d"),*Name(Id),Id);}
    const TCHAR* TraitName(int32 I) const;
    int32 Percent(const FLifeRow& Row,int32 I) const;
    static FString Time(int32 Tick);
    FLifePosition Position() const;
    void ClearBindings();
    void Push();
    bool SetSelection(int32 Id);
    void Select(int32 Id);
    void At(int32 Tick);
    void Results(const FLifeFilter& Filter);
};
