// Enter over a changed lesson. Every capture uses the same paused live frame.
if(Capture>=50){
    if(Capture==50){
        Act(EKeys::SpaceBar);
        if(!Page(ELearnTopic::Credit,true)||!Click(EKeys::Seven)||LightSample!=1||bCompareLight)
            return Fail(TEXT("light history link"));
    }else if(Capture<=62){
        const int32 Order[]={1,0,2};
        const TCHAR* const Shots[]={TEXT("Light17"),TEXT("Light257"),TEXT("Light497")};
        const int32 Index=Order[(Capture-51)/4];
        if(!Page(ELearnTopic::Credit,true)||LightSample!=Index||!Unchanged())
            return Fail(TEXT("light history sample or clock"));
        switch((Capture-51)%4){
          case 0:
            if(bCompareLight)return Fail(TEXT("stale light comparison"));
            ShotOf(Shots[Index]);
            break;
          case 1:
            if(!Click(EKeys::SpaceBar)||!bCompareLight)return Fail(TEXT("show light replay"));
            break;
          case 2:
            ShotOf(*(FString(Shots[Index])+TEXT("-try")));
            break;
          case 3:
            if(Index==1&&!Click(EKeys::Left))return Fail(TEXT("earlier light"));
            if(Index==0&&!Click(EKeys::Three))return Fail(TEXT("later light"));
            if(Index==2){
                Act(EKeys::Enter);
                if(bCompareLight||!Click(EKeys::Right)||LightSample!=0)return Fail(TEXT("undo or wrap light"));
            }
            break;
        }
    }else{
        if(!Click(EKeys::Seven)||LightSample!=INDEX_NONE||bCompareLight||!Page(ELearnTopic::Credit,true)||!Unchanged())
            return Fail(TEXT("return from light history"));
        Capture=30;
        return;
    }
    ++Capture;
    return;
}
