#include "Landfall.h"
#include "JournalWords.h"

namespace
{
struct FJournalStory
{
    int32 Priority = 0;
    FString Title;
    FString Detail;
    FString SiblingUpdate;

    // First candidate wins a tie. Within each event ring we read newest first.
    void Consider(int32 Rank, const FString& Heading, const FString& Caption)
    {
        if (Rank <= Priority) return;
        Priority = Rank;
        Title = Heading;
        Detail = Caption;
    }
};

void ReadWildStories(const FLumeFrame& Frame, int32 Previous, FJournalStory& Story, bool LiveOnly)
{
    for (int32 Index = Frame.Beats.Num() - 1; Index >= 0; --Index)
    {
        const FLumeBeat& Beat = Frame.Beats[Index];
        if (Beat.Tick <= Previous) break;
        if (Beat.Kind == LL_PURSUIT)
            Story.Consider(4, FWildlife::Describe(Beat, Frame.Seed), LiveOnly ? TEXT("Press Enter to look closer.") :
                TEXT("Find the pursuit in A. F3 plays highlights."));
        if (Beat.Kind == LL_SCAVENGE)
            Story.Consider(2, FWildlife::Describe(Beat, Frame.Seed), TEXT("Unconsumed tissue slowly feeds the habitat."));
    }
}

void ReadMilestones(const LLHistory& History, uint32 Seed, int32 Previous, FJournalStory& Story)
{
    for (int32 Page = 0; Page < LL_PAGES; ++Page)
    {
        const LLMemory& Mark = History.marks[Page];
        if (Mark.tick <= Previous || Mark.tick <= 0 || Page == LL_LANDFALL) continue;
        Story.Consider(5, LumeBook::Title(Page, History, Seed), LumeBook::Detail(Page, History, Seed));
    }
}

void ReadShelterStories(const LLMaterials& Reeds, uint32 Seed, int32 Previous, FJournalStory& Story)
{
    // More than one encounter can pass in a frame. A name requires a matching date.
    if (Reeds.firstMove > Previous && Reeds.movePiece > 0 && Reeds.movePiece <= Reeds.count)
    {
        const LLFrond& Piece = Reeds.pieces[Reeds.movePiece - 1];
        const FString Title = Piece.moveTick == Reeds.firstMove && Piece.owner
            ? LumeName(Piece.owner, Seed) + TEXT(" moved a frond") : FString(TEXT("A frond has moved"));
        Story.Consider(6, Title, TEXT("Press B for field notes or X to follow a carrier."));
    }
    if (Reeds.firstTool > Previous)
        Story.Consider(7, TEXT("A patch of shade"), TEXT("A Lume spent less energy where a frond was moved."));
    if (Reeds.firstBuild > Previous)
        Story.Consider(6, TEXT("The first bond"), TEXT("Two wet fronds caught together. Will the bond hold?"));
    if (Reeds.firstRepair > Previous)
        Story.Consider(5, TEXT("Joined again"), TEXT("A frond from a broken bond has caught another."));
    if (Reeds.firstShared > Previous && Reeds.sharedPiece > 0 && Reeds.sharedPiece <= Reeds.count)
    {
        const LLFrond& Piece = Reeds.pieces[Reeds.sharedPiece - 1];
        const FString Detail = Piece.foreignTick == Reeds.firstShared && Piece.foreignUser && Piece.maker
            ? LumeName(Piece.foreignUser, Seed) + TEXT(" found shade under a frond ") + LumeName(Piece.maker, Seed) + TEXT(" moved.")
            : FString(TEXT("Another Lume saved energy beneath a moved frond."));
        Story.Consider(8, TEXT("Shade for another"), Detail);
    }
}

// Only earlier retained events can establish parentage or a repeated lesson.
bool IsRecordedChild(const LLHistory& History, int32 Before, int32 First, int32 Child, int32 Parent)
{
    for (int32 Index = Before - 1; Index >= First; --Index)
    {
        const LLMemory& Birth = History.events[Index % LL_HISTORY_CAP];
        if (Birth.type == LL_BORN && Birth.a == Child) return Birth.b == Parent;
    }
    return false;
}

bool IsFirstLesson(const LLHistory& History, int32 Before, int32 First, const LLMemory& Lesson)
{
    for (int32 Index = Before - 1; Index >= First; --Index)
    {
        const LLMemory& Prior = History.events[Index % LL_HISTORY_CAP];
        if (Prior.type == LL_TAUGHT && Prior.a == Lesson.a && Prior.b == Lesson.b) return false;
    }
    return true;
}

void ReadFamilyStories(const FLumeClock& Clock, const FLumeBody& Animal, int32 Kin, int32 Previous,
                       float Delay, const FString& Discovery, bool ShowingDiscovery, FJournalStory& Story)
{
    const LLHistory& History = Clock.Record();
    const int32 Id = Clock.Frame.Focus;
    const LLPerson* Focus = Clock.Person(Animal.Id);
    const auto Name = [&](int32 Who) { return LumeName(Who, Clock.Frame.Seed); };
    const int32 First = FMath::Max(0, History.total - LL_HISTORY_CAP);
    for (int32 Index = History.total - 1; Index >= First; --Index)
    {
        const LLMemory& Event = History.events[Index % LL_HISTORY_CAP];
        if (Event.tick <= Previous) break;
        if (Event.type == LL_BORN && Event.detail > 10 && Event.detail % 5 == 0 && Event.detail == History.generation)
        {
            Story.Consider(2, FString::Printf(TEXT("Generation %d"), Event.detail),
                Name(Event.a) + TEXT(" has joined ") + Name(Event.b) + TEXT("'s family."));
        }
        if (Event.type == LL_BORN && Event.b == Id)
        {
            Story.Consider(11, Name(Event.a) + TEXT(" is born"),
                FString::Printf(TEXT("A child of %s, born into generation %d."), *Name(Id), Event.detail));
        }
        else if (Event.type == LL_DIED && Focus && Event.root == Focus->root && Event.a != Id)
        {
            const bool Child = IsRecordedChild(History, Index, First, Event.a, Id);
            if (!Child && Animal.Parent != Event.a) continue;
            const FString Link = Child ? TEXT("child") : TEXT("parent");
            Story.Consider(10, Name(Event.a) + TEXT(" has died"), FString::Printf(TEXT("%s's %s %s."),
                *Name(Id), *Link, Event.detail ? TEXT("reached old age") : TEXT("ran out of energy")));
        }
        else if (Event.type == LL_MEAL && (Event.a == Id || Event.a == Kin))
        {
            Story.Consider(7, Name(Event.a) + TEXT(" found a first meal"), Event.a == Id
                ? FString(TEXT("Watch the light spread through the body.")) : TEXT("Press J to follow ") + Name(Event.a) + TEXT("."));
        }
        else if (Event.type == LL_TAUGHT && (Event.b == Id || Event.a == Id))
        {
            if (!IsFirstLesson(History, Index, First, Event)) continue;
            const LLPerson* Tutor = Clock.Person(Event.b);
            if (Event.a == Id && Tutor && Tutor->parent && Tutor->parent == Animal.Parent &&
                Event.tick - Animal.Birth < 16 * 8 && ShowingDiscovery && Discovery == Name(Animal.Parent) + TEXT(" has died"))
            {
                Story.SiblingUpdate = Name(Event.b) + TEXT(" has just taught ") + Name(Id) + TEXT(", a younger sibling.");
            }
            Story.Consider(Event.b == Id ? 6 : 3, Name(Event.a) + TEXT(" copied ") + Name(Event.b),
                Clock.IsProjection() ? TEXT("Watch the next turn.") : TEXT("Did the next turn change? Press Z to compare the paths."));
        }
        else if (Event.type == LL_GIFT && Event.a == Id && Delay <= -10.f)
        {
            Story.Consider(1, Name(Id) + TEXT(" shared energy"), Name(Event.b) + TEXT(" received a gift. Watch their energy levels."));
        }
        else if (Event.type == LL_PAIR && (Event.a == Id || Event.b == Id))
        {
            Story.Consider(3, TEXT("A meal for two"), Name(Event.a) + TEXT(" and ") + Name(Event.b) + TEXT(" opened a food pearl together."));
        }
    }
}
}

bool ALumeStage::ObserveStories(float Dt)
{
    // Advance the notification window even while a panel or rewind hides it.
    const LLHistory& History = Simulation.Record();
    const FLumeFrame& Frame = Simulation.Frame;
    const int32 Previous = StoryTick;
    StoryTick = History.tick;
    StoryDelay -= Dt;
    if (Previous < 0 || History.tick <= Previous || Simulation.InPast() || bHiddenUI || bPanel ||
        bJournal || bWorks || AgeFilm >= 0. || Shot == 2 || Shot == 3)
        return false;
    const FLumeBody* Animal = Frame.Get(Frame.Focus);
    if (!Animal || (History.tick < 460 && !Frame.bWild)) return false;

    FJournalStory Story;
    if (Frame.bWild && StoryDelay <= 0.f && Wild.Captions)
        ReadWildStories(Frame, Previous, Story, Simulation.IsProjection());
    ReadMilestones(History, Frame.Seed, Previous, Story);
    ReadShelterStories(Simulation.Sample().materials, Frame.Seed, Previous, Story);
    const FLumeBody* Kin = Relative();
    ReadFamilyStories(Simulation, *Animal, Kin ? Kin->Id : 0, Previous, StoryDelay, Discovery, DiscoveryLeft > 0.f, Story);

    // A sibling lesson can extend the existing caption without starting a new one.
    if (!Story.SiblingUpdate.IsEmpty())
    {
        Observation = Story.SiblingUpdate;
        DiscoveryLeft = 7.1f;
    }
    if (Story.Priority == 0 || DiscoveryLeft > 0.f || (Story.Priority < 5 && StoryDelay > 0.f)) return false;
    ShowDiscovery(Story.Title, Story.Detail);
    StoryDelay = Story.Priority > 4 ? 14.f : 21.f;
    return true;
}

// Take a copy before seeking. The clock can switch to a different history.
void ALumeStage::OpenMemory(int32 Page)
{
    if (!bJournal || Page < 0 || Page >= LL_PAGES || bFamily) return;
    const LLMemory Marked = Simulation.Record().marks[Page];
    if (!Marked.tick)
    {
        Note(TEXT("This has not happened yet"));
        return;
    }
    if (Marked.tick < Simulation.Oldest())
    {
        Note(TEXT("The journal remembers this. Replay keeps the last five minutes."));
        return;
    }

    const FString Caption = LumeBook::Title(Page, Simulation.Record(), Simulation.Frame.Seed);
    if (Page == LL_LANDFALL && Landing - 96 >= Simulation.Oldest())
    {
        bJournal = false;
        Replay(true);
        return;
    }

    bJournal = false;
    SeekForViewer(FMath::Max(Simulation.Oldest(), Marked.tick - 38), false);
    const int32 Watch = Simulation.Frame.Get(Marked.a) ? Marked.a : Marked.b;
    if (Simulation.Frame.Get(Watch)) Choose(Watch);
    Shot = Watch ? 0 : 2;
    Rate = 1.;
    bFreeze = false;
    Sound();
    Note(TEXT("Replay    /    ") + Caption);
    FlashTime = 4.9f;
}

void ALumeStage::VisitReach()
{
    if (!Simulation.Record().marks[LL_LANDFALL].tick)
    {
        Note(TEXT("The shore is still unnamed"));
        return;
    }
    if (Shot == 3)
    {
        Shot = 0;
        Choose(Simulation.Frame.Focus);
    }
    else
    {
        Shot = 3;
        bCoastCamera = false;
        bAutoCamera = false;
        bOpeningControls = false;
        DiscoveryLeft = 0.f;
        bPanel = false;
        bJournal = false;
        bWorks = false;
    }
    bCut = true;
    Idle = 0.f;
    bHiddenUI = false;
}
