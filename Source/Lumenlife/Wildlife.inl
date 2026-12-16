// DrawHUD supplies the same metrics and hit rectangles as the live display.
if(A->Wild.Open || (A->Wild.Captions && A->Genesis<0. && A->Film<0. && A->AgeFilm<0. &&
    A->Welcome<=0.f && !A->bHelp && !A->bPanel && !A->bJournal && !A->bWorks && A->Shot<2 && A->FlashTime<=0. && Hero)){
    const FWildlife& Atlas=A->Wild;
    const FLinearColor Coral(1.f,.425f,.35f),Iris(.66f,.60f,1.f),Sky(.39f,.71f,1.f),Rose(1.f,.53f,.78f);
    const auto Tint=[&](int32 Kind){
        switch(Kind){
            case LL_FEED:return Gold;
            case LL_SHARE:return Sky;
            case LL_TAKE:case LL_PURSUIT:return Coral;
            case LL_LOSS:return Gray;
            case LL_SCAVENGE:return Iris;
            case LL_BUD:return Rose;
            default:return Mint;
        }
    };
    const auto Gain=[&](const FLumeBeat& Beat){
        if(Beat.Kind==LL_LOSS||Beat.Value<=0.f)return FString();
        if(Beat.Kind==LL_BUD)return FString::Printf(TEXT("%.0f at birth"),Beat.Value);
        const int32 To=Beat.Kind==LL_GIVE?Beat.B:Beat.A;
        return FString::Printf(TEXT("%s  +%.1f"),*LumeName(To,F.Seed),Beat.Value);
    };
    // Bound the visible mantle in pixels. The same estimate keeps both
    // live captions and replay leaders away from the eyes and transfer.
    const auto ProjectBody=[&](const FLumeBody& Body,FVector2D& Point,float& Radius){
        const double Growth=Body.Parent ? .37+.63*FMath::SmoothStep(0.,.88,(Sim.Cursor()-Body.Birth)/16.) : 1.;
        const double R=Growth*Body.Radius;
        const FVector Centre=Body.Position+FVector::UpVector*(R*(.34+.54*Body.Ground));
        FVector Eye;
        FRotator Orientation;
        PC->GetPlayerViewPoint(Eye,Orientation);
        const FVector Side=FRotator(0.,Orientation.Yaw+90.,0.).Vector();
        FVector2D Edge;
        if(!PC->ProjectWorldLocationToScreen(Centre,Point)||
            !PC->ProjectWorldLocationToScreen(Centre+R*Side,Edge))return false;
        Radius=float(FVector2D::Distance(Edge,Point));
        return true;
    };
    if(!Atlas.Open){
        // Birth and gift, or two directions of a drain, can share a tick.
        // Pick a single clear lane for the entire caption group.
        const int32 Window=FMath::Clamp(FMath::RoundToInt(32.*A->Rate),24,144);
        const FLumeBeat* Captions[2]={};
        int32 Lines=0;
        for(int32 J=F.Beats.Num()-1;J>=0&&Lines<2;--J){
            const FLumeBeat& Beat=F.Beats[J];
            if(F.Tick-Beat.Tick>Window)break;
            if(Beat.Tick<=F.Tick&&(Beat.A==F.Focus||Beat.B==F.Focus))Captions[Lines++]=&Beat;
        }
        if(Lines){
            constexpr float Width=455.f;
            const float Left=28*K,Right=W-(28+Width)*K;
            const float Top=H-(96+36*Lines)*K;
            float CostLeft=0.f,CostRight=.30f;
            const auto Avoid=[&](const FLumeBody* Body){
                FVector2D Point;
                float R=0.f;
                if(!Body||!ProjectBody(*Body,Point,R))return;
                const float Size=FMath::Max(25*K,R*1.4f);
                const float DY=FMath::Abs(float(Point.Y)-FMath::Clamp(float(Point.Y),Top,Top+36*Lines*K));
                const float Weight=1.f-FMath::SmoothStep(0.f,Size,DY);
                CostLeft+=Weight*FMath::Clamp((Left+Width*K+Size-float(Point.X))/Size,0.f,1.f);
                CostRight+=Weight*FMath::Clamp((float(Point.X)+Size-Right)/Size,0.f,1.f);
            };
            Avoid(Hero);
            int32 Previous=0;
            for(int32 I=0;I<Lines;++I){
                const FLumeBeat& Beat=*Captions[I];
                const int32 Id=Beat.A==F.Focus?Beat.B:Beat.A;
                if(Id&&Id!=Previous)Avoid(F.Get(Id));
                Previous=Id;
            }
            const float L=CostLeft<=CostRight?Left:Right;
            for(int32 I=0;I<Lines;++I){
                const FLumeBeat& Beat=*Captions[Lines-I-1];
                const float Opacity=1.f-FMath::SmoothStep(.74f,1.f,float(F.Tick-Beat.Tick)/Window);
                const FString Amount=Gain(Beat);
                const float Y=Top+36*I*K;
                Box(L,Y,Width,34,Alpha(Panel,Opacity*.87f));
                Box(L,Y,2,34,Alpha(Tint(Beat.Kind),Opacity));
                Fit(FWildlife::Describe(Beat,F.Seed),L+13*K,Y+6*K,18,Amount.IsEmpty()?430:306,Alpha(White,Opacity));
                if(!Amount.IsEmpty())Fit(Amount,L+(Width-13)*K,Y+6*K,17,112,Alpha(Tint(Beat.Kind),Opacity),1);
            }
        }
    }else{
        const float X=Atlas.Playback?28*K:W*.5f-650*K,Y=Atlas.Playback?19*K:H*.5f-353*K;
        auto TextAt=[&](const FString& Caption,float U,float V,float Size,float Span,FLinearColor Hue,float Align=0.f){
            Fit(Caption,X+U*K,Y+V*K,Size,Span,Hue,Align);
        };
        auto Fill=[&](float U,float V,float Width,float Height,FLinearColor Hue){
            Box(X+U*K,Y+V*K,Width,Height,Hue);
        };
        auto Action=[&](const FString& Caption,float U,float V,float Span,FKey Command,bool On=false){
            Button(Caption,X+U*K,Y+V*K,Span,Command,On);
        };
        if(Atlas.Playback){
            const FLumeBeat& Beat=Atlas.Choices[Atlas.Index];
            const bool Before=F.Tick<Beat.Tick;
            const FLinearColor Hue=Before?Mint:Tint(Beat.Kind);
            const float Width=W/K-56.f;
            const float Foot=H/K-82.f;
            EdgeWash(false,168.f);
            EdgeWash(true,105.f);

            // Give both gains equal space at the edge. Never reveal an
            // outcome or identify the taker before the contact tick.
            const FString Timecode=FString::Printf(TEXT("%s     /     %+.2f s     /     %s"),
                *Clock(F.Tick/16),(Sim.Cursor()-Beat.Tick)/16.,Atlas.Playing?TEXT("¼ speed"):TEXT("Paused"));
            const FLumeBeat* Return=FWildlife::ReturnDrain(F,Beat);
            const FLumeBeat* Together=nullptr;
            if(Return&&F.Tick-Beat.Tick<=17)Together=Return;
            else for(int32 I=F.Beats.Num()-1;I>=0;--I){
                const FLumeBeat& Other=F.Beats[I];
                if(Other.Tick<F.Tick-17)break;
                if(Other.Tick>F.Tick)continue;
                if(Other.Tick==Beat.Tick&&Other.A==Beat.A&&Other.B==Beat.B&&Other.Kind==Beat.Kind)continue;
                if(Other.A!=Beat.A&&Other.B!=Beat.A&&(!Beat.B||(Other.A!=Beat.B&&Other.B!=Beat.B)))continue;
                Together=&Other;
                break;
            }
            const FString Title=Before?FString(TEXT("Approach")):FWildlife::Describe(Beat,F.Seed);
            const FString TitleGain=Before?FString():Gain(Beat);
            FString Extra,ExtraGain;
            if(Together){
                Extra=Together==Return?
                    FString::Printf(TEXT("Same moment    /    %s also took energy"),*LumeName(Beat.B,F.Seed)):
                    FWildlife::Describe(*Together,F.Seed);
                ExtraGain=Gain(*Together);
            }
            // The edge wash alone can lose the second line over sun-glitter.
            // Size its backing to the words, leaving the rest of the view open.
            const auto LineEnd=[&](const FString& Text,const FString& Amount,float Px){
                return FMath::Min(545.f,TextWidth(Text,Px))+
                    (Amount.IsEmpty()?13.f:31.f+FMath::Min(170.f,TextWidth(Amount,18)));
            };
            float Extent=FMath::Max(TextWidth(Timecode,16),LineEnd(Title,TitleGain,24));
            if(Together)Extent=FMath::Max(Extent,LineEnd(Extra,ExtraGain,19));
            Fill(-12,-6,Extent+28,Together?92:67,Alpha(Navy,.64f));
            TextAt(Timecode,0,0,16,430,Hue);
            const auto Headline=[&](const FString& Text,const FString& Amount,FLinearColor Tone,float V,bool Secondary){
                const float Px=Secondary?19.f:24.f;
                const float Span=FMath::Min(545.f,TextWidth(Text,Px));
                Fill(0,V+4,2,Secondary?16:21,Tone);
                TextAt(Text,13,V,Px,545,Secondary?Tone:White);
                if(!Amount.IsEmpty())TextAt(Amount,Span+31,V+(Secondary?1:3),18,170,Tone);
            };
            Headline(Title,TitleGain,Hue,25,false);
            if(Together)Headline(Extra,ExtraGain,Tint(Together->Kind),58,true);
            const float Menu=Width-487;
            const auto Tool=[&](const FString& Caption,float U,float V,float Span,FKey Key,bool Active=false){
                RailButton(Caption,X+U*K,Y+V*K,Span,Key,Active);
            };
            Bar(X+Menu*K,Y+3*K,487);
            Tool(TEXT("H   Hide"),Menu,3,95,EKeys::H);
            Tool(TEXT("R   Again"),Menu+95,3,107,EKeys::R);
            Tool(A->IsLifeClip()?TEXT("Esc   Tree"):Atlas.Hunts?TEXT("Esc   Log"):TEXT("Esc   Atlas"),Menu+202,3,114,EKeys::Escape);
            Tool(TEXT("End   Back to live"),Menu+316,3,171,EKeys::End);

            // Keep both labels on the outside. For a small bud, shorten
            // the leader to the actual growing silhouette.
            FVector2D Points[2];
            float Radius[2]={};
            bool Seen[2]={};
            for(int32 I=0;I<2;I++){
                const FLumeBody* Body=F.Get(I?Beat.B:Beat.A);
                if(Body)Seen[I]=ProjectBody(*Body,Points[I],Radius[I]);
            }
            for(int32 I=0;I<2;I++){
                if(!Seen[I])continue;
                const float Side=Seen[1-I]?((Points[0].X<Points[1].X)==(I==0)?-1.f:1.f):1.f;
                const float PX=(Points[I].X-X)/K,PY=(Points[I].Y-Y)/K;
                const float R=FMath::Min(240.f,Radius[I]/K);
                const float U=FMath::Clamp(PX+Side*(132.f+1.38f*R),60.f,Width-60.f);
                const float V=FMath::Clamp(PY-(44.f+.61f*R),111.f,Foot-47.f);
                const FLinearColor Accent=Before||I?White:Hue;
                const float PinX=PX+Side*.47f*R,PinY=PY-.27f*R;
                DrawLine(X+K*(U-Side*52.f),Y+K*V,X+K*PinX,Y+K*PinY,Navy,2.5f*K);
                DrawLine(X+K*(U-Side*52.f),Y+K*V,X+K*PinX,Y+K*PinY,Accent,K);
                Fill(PinX-3,PinY-3,6,6,Navy);
                Fill(PinX-1.5f,PinY-1.5f,3,3,Accent);
                Fill(U-52,V-15,104,30,Alpha(Navy,.91f));
                TextAt(LumeName(I?Beat.B:Beat.A,F.Seed),U,V-11,18,90,Accent,.5f);
            }
            const float Length=FMath::Max(1,Atlas.Stop-Atlas.Start);
            const float Progress=FMath::Clamp(float(Sim.Cursor()-Atlas.Start)/Length,0.f,1.f);
            const float Transport=Atlas.Highlights.IsEmpty()?607.f:777.f;
            const float Start=(Width-Transport)*.5f;
            Fill(Start,Foot-11,Transport,2,Petrol);
            Fill(Start,Foot-11,Transport*Progress,2,Hue);
            Fill(Start+(Transport-2)*(Beat.Tick-Atlas.Start)/Length,Foot-15,2,10,White);
            Bar(X+Start*K,Y+Foot*K,Transport);
            Tool(Atlas.Playing?TEXT("Space   Pause"):TEXT("Space   Play"),Start,Foot,161,EKeys::SpaceBar,true);
            Tool(TEXT("Left   -1 tick"),Start+161,Foot,144,EKeys::Left);
            Tool(TEXT("1   Moment"),Start+305,Foot,133,EKeys::One);
            Tool(TEXT("Right   +1 tick"),Start+438,Foot,169,EKeys::Right);
            if(!Atlas.Highlights.IsEmpty())Tool(
                FString::Printf(TEXT("F3   Next   %d / %d"),Atlas.Scene+1,Atlas.Highlights.Num()),Start+607,Foot,170,EKeys::F3);
            return;
        }
        const FLinearColor Ink(.005f,.020f,.039f),Line(.027f,.087f,.120f);
        DrawRect(Alpha(Navy,.55f),0,0,W,H);
        Fill(0,0,1300,706,Panel);
        Fill(0,0,1300,2,Mint);
        TextAt(A->WorldLabel.ToUpper()+TEXT("     /     ")+Clock(F.Tick/16)+(Sim.InPast()?TEXT("     /     REWIND"):TEXT("     /     PAUSED")),
            29,20,16,475,Mint);
        if(Atlas.Hunts){
#include "PursuitLog.inl"
            return;
        }
        TextAt(TEXT("Wildlife atlas"),27,42,37,203,White);
        Action(TEXT("F12   Learn more…"),236,40,163,EKeys::F12);
        Action(TEXT("F4    Pursuit log"),409,29,183,EKeys::F4);
        if(Atlas.Choices.Num())Action(TEXT("F3    Play highlights"),604,29,208,EKeys::F3,true);
        Action(Atlas.Captions?TEXT("F2    Captions on"):TEXT("F2    Captions off"),822,29,193,EKeys::F2,Atlas.Captions);
        Action(TEXT("Esc    Return"),1024,29,153,EKeys::Escape);
        Action(TEXT("End    Live"),1186,29,91,EKeys::End);
        Fill(29,103,1242,1,Line);
        Fill(644,122,1,554,Line);
        const int32 Count=Atlas.Choices.Num();
        const int32 Page=Atlas.Index/FWildlife::Rows;
        const int32 Pages=Count?1+(Count-1)/FWildlife::Rows:1;
        TextAt(Atlas.Personal?LumeName(Atlas.Focus,F.Seed)+TEXT("'s encounters"):TEXT("Around this world"),29,120,25,318,White);
        if(Atlas.Focus)Action(Atlas.Personal?TEXT("Tab    Show everyone"):TEXT("Tab    Only ")+LumeName(Atlas.Focus,F.Seed),388,116,228,EKeys::Tab,Atlas.Personal);
        TextAt(TEXT("Select a moment to replay it in slow motion."),29,162,17,578,Gray);
        if(!Count){
            TextAt(Atlas.Personal?TEXT("No recent encounters for this Lume"):TEXT("The first encounter is still to come"),
                323,348,24,548,White,.5f);
            TextAt(Atlas.Personal?TEXT("Press Tab for the whole world."):TEXT("Close the atlas and let time pass."),
                323,392,19,506,Mint,.5f);
        }
        for(int32 Row=0;Row<FWildlife::Rows;++Row){
            const int32 Index=Page*FWildlife::Rows+Row;
            if(Index>=Count)break;
            const FLumeBeat& Beat=Atlas.Choices[Index];
            const FLinearColor Hue=Tint(Beat.Kind);
            const float V=201+65*Row;
            const bool Hovered=Target(X+29*K,Y+V*K,587,61,FWildlife::RowKey(Row));
            const bool Selected=Index==Atlas.Index;
            Fill(29,V,587,61,Hovered||Selected?Petrol:Ink);
            Fill(29,V,3,61,Hue);
            TextAt(FString::FromInt(Row+1),55,V+18,19,21,Hovered||Selected?White:Gray,.5f);
            TextAt(FWildlife::Kind(Beat.Kind),82,V+5,16,174,Hue);
            TextAt(Clock(Beat.Tick/16),596,V+5,16,121,Gray,1);
            TextAt(FWildlife::Describe(Beat,F.Seed),82,V+27,20,504,White);
        }
        if(Count){
            Action(TEXT("Enter    Watch"),29,604,174,EKeys::Enter,true);
            Action(TEXT("PgUp"),309,604,88,EKeys::PageUp);
            TextAt(FString::Printf(TEXT("%d  /  %d"),Page+1,Pages),450,613,17,87,Gray,.5f);
            Action(TEXT("PgDn"),504,604,112,EKeys::PageDown);
            const auto& Current=Atlas.Choices[Atlas.Index];
            Action(FString::Printf(TEXT("F5   Tree   /   %s #%d"),*LumeName(Current.A,F.Seed),Current.A),29,654,275,EKeys::F5);
            if(Current.B)Action(FString::Printf(TEXT("F7   Tree   /   %s #%d"),*LumeName(Current.B,F.Seed),Current.B),315,654,301,EKeys::F7);
        }
        if(!Hero){
            TextAt(TEXT("Waiting for a living subject"),959,349,25,530,Gray,.5f);
            return;
        }

        // A diagram of each real body at a common size. The lobe count,
        // extent of the fins, colour and shell describe inherited traits.
        auto Portrait=[&](const FLumeBody& L,float U,float V,float R){
            const FLinearColor Tissue=L.Colour*.73f+White*.27f;
            const int32 Lobes=L.Pairs+2;
            const float Radius=R*(.79f+.21f*L.Traits[2]);
            const float Width=Radius*(.78f+.21f*L.Traits[0]);
            const float Height=Radius*(.72f+.22f*L.Plate);
            auto Edge=[&](float Angle,float Scale){
                const float Swell=1.f+(.065f+.054f*L.Traits[1])*FMath::Cos(Lobes*Angle);
                return FVector2D(U+Width*FMath::Cos(Angle)*Scale*Swell,V+Height*FMath::Sin(Angle)*Scale*Swell);
            };
            auto Stroke=[&](FVector2D P,FVector2D Q,FLinearColor Colour,float Size){
                DrawLine(X+K*P.X,Y+K*P.Y,X+K*Q.X,Y+K*Q.Y,Colour,K*Size);
            };
            FCanvasTriangleItem Shell(FVector2D::ZeroVector,FVector2D::ZeroVector,FVector2D::ZeroVector,GWhiteTexture);
            Shell.BlendMode=SE_BLEND_Translucent;
            Shell.TriangleList.Reset(128);
            const auto Screen=[&](FVector2D P){return FVector2D(X,Y)+P*K;};
            for(int32 I=0;I<64;I++){
                const float T=I*.09817477f,T1=(I+1)*.09817477f;
                for(int32 Layer=0;Layer<2;Layer++){
                    FCanvasUVTri& Tri=Shell.TriangleList.AddDefaulted_GetRef();
                    const float Scale=Layer?.45f:1.f;
                    Tri.V0_Pos=Screen(FVector2D(U,V));
                    Tri.V1_Pos=Screen(Edge(T,Scale));Tri.V2_Pos=Screen(Edge(T1,Scale));
                    Tri.V0_Color=Layer?Gold:Alpha(Tissue,.12f);
                    Tri.V1_Color=Tri.V2_Color=Alpha(Tissue,Layer?0.f:.5f-.23f*L.Veil);
                }
            }
            Canvas->DrawItem(Shell);
            for(int32 I=0;I<64;I++){
                const float T=I*.09817477f,T1=(I+1)*.09817477f;
                Stroke(Edge(T,1.f),Edge(T1,1.f),Tissue,1.f+1.2f*L.Plate);
                Stroke(Edge(T,.55f),Edge(T1,.55f),Tissue*.53f,1.f);
            }
            for(int32 J=0;J<Lobes;J++){
                const float T=J*6.2831853f/Lobes;
                Stroke(Edge(T,.14f),Edge(T,.7f),Tissue,1.4f);
                for(float Sign:{-1.f,1.f}){
                    Stroke(Edge(T,.66f),Edge(T+Sign*.20f,.97f),Alpha(Tissue,.65f),1.f);
                    Stroke(Edge(T,.98f),Edge(T+Sign*.08f,1.09f+.12f*L.Burst),Tissue,1.2f);
                }
            }
            for(float Sign:{-1.f,1.f}){
                Stroke(Edge(Sign*.26f,.68f),Edge(Sign*.12f,1.f+.25f*L.Fang),White,1.6f);
            }
            Fill(U-3,V-3,6,6,Gold);
        };

        const FLumeBody* Earlier=Atlas.Ancestors.IsValidIndex(Atlas.Ancestor)?&Atlas.Ancestors[Atlas.Ancestor]:nullptr;
        const FString Name=LumeName(Hero->Id,F.Seed);
        TextAt(Name,674,120,26,145,White);
        TextAt(FString::Printf(TEXT("Generation %d"),Hero->Generation),674,157,17,161,Mint);
        if(Atlas.Ancestors.Num()>1){
            Action(TEXT("Left    Older"),967,122,146,EKeys::Left);
            Action(TEXT("Right    Newer"),1121,122,150,EKeys::Right);
        }
        Portrait(*Hero,753,248,55);
        TextAt(TEXT("Followed Lume"),753,321,17,159,Mint,.5f);
        if(Earlier){
            Portrait(*Earlier,913,248,55);
            TextAt(LumeName(Earlier->Id,F.Seed),913,321,18,147,Gold,.5f);
            TextAt(FString::Printf(TEXT("Gen %d"),Earlier->Generation),913,345,16,147,Gray,.5f);
        }else{
            TextAt(Hero->Parent?TEXT("No portrait"):TEXT("Founder"),914,235,19,147,Gray,.5f);
        }
        TextAt(TEXT("Inherited traits"),1022,180,18,217,White);
        const TCHAR* LabelsWild[]={TEXT("Fang"),TEXT("Armour"),TEXT("Veil"),TEXT("Burst"),TEXT("Scavenging")};
        const TCHAR* Descriptions[]={
            TEXT("Larger fangs improve drains. They cost energy and make lights less nourishing."),
            TEXT("Heavy armour reduces losses in a drain and slows its wearer."),
            TEXT("A veil hides slow movements. Bright signals can give a Lume away."),
            TEXT("A stronger burst gives a brief surge of speed before fatigue sets in."),
            TEXT("Scavengers find and digest remains more easily at a cost to plant digestion.")};
        const TCHAR* LabelsClassic[]={TEXT("Speed"),TEXT("Senses"),TEXT("Size"),TEXT("Learning"),TEXT("Imitation")};
        const auto Trait=[&](const FLumeBody& L,int32 I){
            const float WildTraits[]={L.Fang,L.Plate,L.Veil,L.Burst,L.Rot};
            return FMath::Clamp(F.bWild?WildTraits[I]:L.Traits[I],0.f,1.f);
        };
        int32 Hover=INDEX_NONE;
        for(int32 I=0;I<5;++I){
            const float Current=Trait(*Hero,I),V=216+30*I;
            if(F.bWild&&MouseX>=X+1020*K&&MouseX<=X+1272*K&&MouseY>=Y+(V-5)*K&&MouseY<Y+(V+25)*K)Hover=I;
            TextAt(F.bWild?LabelsWild[I]:LabelsClassic[I],1022,V,16,93,Hover==I?White:Gray);
            Fill(1121,V+8,99,5,Line);
            Fill(1121,V+8,99*Current,5,Mint);
            if(Earlier)Fill(1120+99*Trait(*Earlier,I),V+4,2,13,Gold);
            TextAt(FString::Printf(TEXT("%.0f%%"),100.f*Current),1271,V,16,43,White,1);
        }
        if(Hover!=INDEX_NONE)TextAt(Descriptions[Hover],674,382,17,594,Mint);
        else if(Earlier){
            TextAt(FString::Printf(TEXT("Gold marks show %s's traits, %d %s earlier."),
                *LumeName(Earlier->Id,F.Seed),Hero->Generation-Earlier->Generation,
                Hero->Generation-Earlier->Generation==1?TEXT("generation"):TEXT("generations")),674,382,17,593,Gold);
        }else TextAt(Hero->Parent?TEXT("The parent is outside the portrait archive."):TEXT("The founding generation has no recorded ancestors."),
            674,382,17,592,Gray);
        Fill(674,423,598,1,Line);
        if(F.bWild){
            TextAt(TEXT("Where the energy came from"),674,446,23,560,White);
            TextAt(TEXT("Lifetime intake from food and drains. Gifts are excluded."),674,483,17,586,Gray);
            const float Amounts[]={Hero->Gathered,Hero->Stolen,Hero->Recycled};
            const float Total=Amounts[0]+Amounts[1]+Amounts[2];
            const TCHAR* Labels[]={TEXT("Lights and pearls"),TEXT("Drains"),TEXT("Remains")};
            const FLinearColor Colours[]={Gold,Coral,Iris};
            Fill(674,528,598,10,Line);
            float Left=674.f;
            for(int32 J=0;J<3;++J){
                const float U=674+J*200;
                const float Span=Total>0?598*Amounts[J]/Total:0.f;
                if(Span>0)Fill(Left,528,Span,10,Colours[J]);
                Left+=Span;
                TextAt(Labels[J],U,555,16,179,Colours[J]);
                TextAt(FString::Printf(TEXT("%.1f"),Amounts[J]),U,581,26,181,White);
            }
            TextAt(FString::Printf(TEXT("%d drains     /     %d after pursuit     /     %d feeds on remains"),
                Hero->Raids,Hero->Pursuits,Hero->Scavenges),674,660,17,593,Gray);
        }else{
            TextAt(TEXT("In this life"),674,446,23,540,White);
            TextAt(FString::Printf(TEXT("%d solo meals     /     %d gifts given     /     %d offspring"),
                Hero->Meals,Hero->Gifts,Hero->Children),674,498,21,570,Mint);
            TextAt(TEXT("Start a wild world to compare sources of energy."),674,660,17,579,Gray);
        }
        return;
    }
}
