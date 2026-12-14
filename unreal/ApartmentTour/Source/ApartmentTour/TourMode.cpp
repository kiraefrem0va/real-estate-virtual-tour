#include "TourMode.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/PlayerController.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "InputCoreTypes.h"
#include "Engine/Canvas.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInterface.h"

namespace {
const TCHAR* Rooms[]{TEXT("hall"),TEXT("kitchen"),TEXT("bedroom"),TEXT("bath")};
const TCHAR* Names[]{TEXT("Прихожая"),TEXT("Кухня-гостиная"),TEXT("Спальня"),TEXT("Санузел")};
const TCHAR* Finishes[]{TEXT("light"),TEXT("wood"),TEXT("dark")};
const TCHAR* Styles[]{TEXT("Светлая"),TEXT("Дерево"),TEXT("Графит")};
const FLinearColor Palette[]{FLinearColor(.76,.72,.61), FLinearColor(.42,.20,.08), FLinearColor(.10,.12,.15)};
const double ViewAngles[]{0., -23., 42., 114.};
const TCHAR* StudioCodes[]{TEXT("basic"),TEXT("linen"),TEXT("mineral")};
const TCHAR* StudioNames[]{TEXT("Мел"),TEXT("Лён"),TEXT("Камень")};
const FLinearColor WallColors[]{FLinearColor(.79,.72,.62),FLinearColor(.58,.42,.29),FLinearColor(.27,.30,.34)};
const FLinearColor StudioFloor[]{FLinearColor(.71,.69,.65), FLinearColor(.53,.43,.32), FLinearColor(.31,.31,.30)};
const FLinearColor StudioWall[]{FLinearColor(.83,.82,.79), FLinearColor(.70,.61,.49), FLinearColor(.44,.46,.47)};
const FVector StudioNodes[]{FVector(-266,-91,0),FVector(98,-53,0),FVector(2,48,0),FVector(-279,102,0),FVector(436,-38,0)};
const TCHAR* StudioRooms[]{TEXT("hall27"),TEXT("living27"),TEXT("sleep27"),TEXT("bath27"),TEXT("balcony27")};
const TCHAR* StudioLabels[]{TEXT("Прихожая"),TEXT("Кухня-гостиная"),TEXT("Спальная зона"),TEXT("Санузел"),TEXT("Балкон")};
const double StudioAngles[]{0.,52.,111.,72.,16.};
const FVector Nodes[]{FVector(-275,-162,0),FVector(78,-169,0),FVector(18,93,0),FVector(-269,139,0)};
}
ATourMode::ATourMode(){ DefaultPawnClass = ATourPawn::StaticClass(); HUDClass=ATourHUD::StaticClass(); }
ATourPawn::ATourPawn(){
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>("Origin"));
    Camera = CreateDefaultSubobject<UCameraComponent>("Eye");
    Camera->SetupAttachment(GetRootComponent());
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    Cube = Mesh.Object; BaseMaterial = Material.Object;
}
void ATourPawn::Paint(UStaticMeshComponent* Part,FLinearColor Color){
    auto* Mat=UMaterialInstanceDynamic::Create(BaseMaterial,Part);
    Mat->SetVectorParameterValue(TEXT("Color"),Color);
    Part->SetMaterial(0,Mat);
}
UStaticMeshComponent* ATourPawn::Block(FVector Center,FVector Size,FLinearColor Color){
    auto* Piece=NewObject<UStaticMeshComponent>(Apartment->GetOwner());
    Piece->SetupAttachment(Apartment); Piece->SetStaticMesh(Cube); Piece->RegisterComponent();
    Piece->SetWorldLocation(Center); Piece->SetWorldScale3D(Size/100.0); Paint(Piece,Color);
    return Piece;
}
void ATourPawn::BuildApartment(){
    auto* Scene=GetWorld()->SpawnActor<AActor>();
    Apartment=NewObject<USceneComponent>(Scene); Scene->SetRootComponent(Apartment); Apartment->RegisterComponent();
    // На сохранённом уровне используем существующие объекты, в Entry собираем сцену из CSV.
    if (!BindEditorLevel()) GenerateInterior(Scene);
    if (Rejected) return;
    for(int32 I=0;I<3;++I){
        auto* Label=NewObject<UTextRenderComponent>(Scene); Label->SetupAttachment(Apartment);
        Label->RegisterComponent(); Label->SetWorldSize(6); Label->SetHorizontalAlignment(EHTA_Center);
        Label->SetTextRenderColor(FColor(255,235,170)); Signs.Add(Label);
    }
}

bool ATourPawn::BindEditorLevel(){
    const FString Map = GetWorld()->GetMapName();
    if (!Map.EndsWith(TEXT("Apartment_K12")) && !Map.EndsWith(TEXT("Studio_K27"))) return false;
    Studio = Map.EndsWith(TEXT("Studio_K27"));
    const int32 Count = Studio ? 5 : 4;
    Floors.SetNum(Count);
    int32 Parts=0;
    for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It){
        auto* Part=It->GetStaticMeshComponent();
        if (!Part || !Part->GetStaticMesh()) continue;
        ++Parts;
        for(int32 I=0;I<Count;++I){
            if (It->ActorHasTag(FName(*FString::Printf(TEXT("TourFloor%d"),I)))) Floors[I]=Part;
            if (It->ActorHasTag(FName(*FString::Printf(TEXT("TourPanel%d"),I)))) Walls[I].Add(Part);
        }
        // Границы пересчитываются при Play, в том числе после перемещения мебели в редакторе.
        if (It->ActorHasTag(TEXT("TourDecor"))) continue;
        const FBox Bounds=Part->Bounds.GetBox();
        const FVector Size=Bounds.GetSize();
        if (Bounds.Max.Z>9 && Bounds.Min.Z<170 && Size.X>1 && Size.Y>1){
            Obstacles.Emplace(FVector2D(Bounds.Min.X-17,Bounds.Min.Y-17),
                              FVector2D(Bounds.Max.X+17,Bounds.Max.Y+17));
        }
    }
    for (int32 I=0;I<Count;++I){
        if (!Floors[I]){
            Rejected=true; Notice=TEXT("В уровне отсутствует пол одной из зон");
            UE_LOG(LogTemp,Error,TEXT("Missing TourFloor%d in %s"),I,*Map);
            break;
        }
    }
    UE_LOG(LogTemp,Display,TEXT("ApartmentTour: level=%s meshes=%d zones=%d"),*Map,Parts,Count);
    return true;
}

void ATourPawn::GenerateInterior(AActor* Scene){
    // Независимые покрытия. Смена материала одной комнаты не затрагивает остальные.
    if(Studio){
        Floors.Add(Block({-272.5,-117.5,-5},{215,325,10},StudioFloor[0]));
        Floors.Add(Block({222.5,0,-5},{315,560,10},StudioFloor[0]));
        // Вторая часть Г-образного пола кухни меняется вместе с панелями этой же зоны.
        Walls[1].Add(Block({-50,-127.5,-5},{230,305,10},StudioFloor[0]));
        Floors.Add(Block({-50,152.5,-5},{230,255,10},StudioFloor[0]));
        Floors.Add(Block({-272.5,162.5,-5},{215,235,10},StudioFloor[0]));
        Floors.Add(Block({450,0,-5},{140,280,10},StudioFloor[0]));
    }else{
    Floors.Add(Block({-300,-175,-5},{300,350,10},Palette[0]));
    Floors.Add(Block({150,-175,-5},{600,350,10},Palette[0]));
    Floors.Add(Block({150,175,-5},{600,350,10},Palette[0]));
    Floors.Add(Block({-300,175,-5},{300,350,10},Palette[0]));
    }
    const FString File = FPaths::ProjectContentDir() /
        (Studio ? TEXT("Tour/studio.csv") : TEXT("Tour/interior.csv"));
    TArray<FString> Rows;
    if(!FFileHelper::LoadFileToStringArray(Rows,*File)){
        Rejected=true; Notice=TEXT("Не найдено описание интерьера");
        return;
    }
    UStaticMesh* Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    UStaticMesh* Sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    for(const FString& Row : Rows){
        TArray<FString> Fields;
        Row.ParseIntoArray(Fields,TEXT(","),false);
        if(Fields.Num()!=16 || FCString::Atoi(*Fields[13])>=0)continue;
        auto Value=[&Fields](int32 I){return FCString::Atod(*Fields[I]);};
        const FVector Center(Value(1)*100,Value(2)*100,Value(3)*100);
        const FVector Size(Value(4)*100,Value(5)*100,Value(6)*100);
        FLinearColor Tint(Value(10),Value(11),Value(12));
        if(Studio && Fields[14]==TEXT("21")) Tint*=3.f;
        if(Fields[14]==TEXT("11")) Tint*=4.f;
        if(Fields[14]==TEXT("12")) Tint*=3.f;
        auto* Part=Block(Center,Size,Tint);
        if(Fields[0]==TEXT("cyl") && Cylinder)Part->SetStaticMesh(Cylinder);
        if(Fields[0]==TEXT("orb") && Sphere)Part->SetStaticMesh(Sphere);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        // Вертикальная проекция мебели и стен. Ковры и подвесные светильники не преграждают путь.
        if(Center.Z+Size.Z*.5>9 && Center.Z-Size.Z*.5<170 && Size.X>1 && Size.Y>1){
            const FVector2D Half(Size.X*.5+17,Size.Y*.5+17);
            const FVector2D Mid(Center.X,Center.Y);
            Obstacles.Emplace(Mid-Half,Mid+Half);
        }
        Part->SetWorldRotation(FRotator(-FMath::RadiansToDegrees(Value(8)),
                          FMath::RadiansToDegrees(Value(9)),-FMath::RadiansToDegrees(Value(7))));
    }
    // Отдельные внутренние панели не меняют цвет стены в соседней комнате.
    auto Panel=[this](int32 Index,FVector At,FVector Size){
        Walls[Index].Add(Block(At,Size,Studio?StudioWall[0]:WallColors[0]));
    };
    if(Studio){
        Panel(0,{-374,-116,140},{1,318,279});
        Panel(0,{-272,-274,140},{204,1,279});
        Panel(1,{106,-274,140},{535,1,279});
        Panel(1,{220,274,140},{309,1,279});
        Panel(2,{-159,150,140},{1,248,279});
        Panel(2,{-47,274,140},{223,1,279});
        Panel(3,{-374,162,140},{1,221,279});
        Panel(3,{-171,162,140},{1,221,279});
        Panel(4,{450,-135,55},{139,1,108});
        Panel(4,{450,135,55},{139,1,108});
        // Освещение дальнего плана и городской застройки.
        for(double X : {700.,1500.,2250.}){
            auto* Sky=NewObject<UPointLightComponent>(Scene);
            Sky->SetupAttachment(Apartment); Sky->RegisterComponent();
            Sky->SetWorldLocation({X,0.,550.}); Sky->SetLightColor(FLinearColor(.78,.89,1.));
            Sky->SetAttenuationRadius(3400); Sky->SetIntensity(34000); Sky->SetCastShadows(false);
        }
    }else{
        Panel(0,{-444,-175,140},{1,333,279});
        Panel(0,{-300,-344,140},{286,1,279});
        Panel(1,{150,-344,140},{586,1,279});
        Panel(1,{268,-6,140},{350,1,279});
        Panel(2,{150,344,140},{586,1,279});
        Panel(2,{268,6,140},{350,1,279});
        Panel(3,{-444,175,140},{1,333,279});
        Panel(3,{-300,344,140},{286,1,279});
    }
    const FLinearColor Joint(.15,.115,.08);
    for(int I=1;I<(Studio?24:28);I++)
        Block({0,Studio ? -280.+23.333*I : -350.+25.*I,.02},{Studio?750.:890.,.12,.04},Joint);
    for(double Y : {-172.,172.}){
        auto* Window=NewObject<UPointLightComponent>(Scene);
        Window->SetupAttachment(Apartment); Window->RegisterComponent();
        Window->SetWorldLocation({Studio ? 347. : 385.,Y,193});
        Window->SetLightColor(FLinearColor(.91,.955,1.0));
        Window->SetIntensity(3400); Window->SetAttenuationRadius(600);
        Window->SetCastShadows(false);
    }
    for(int I=0;I<(Studio?5:4);++I){
        const FVector P=Studio ? StudioNodes[I] : Nodes[I];
        auto* Light=NewObject<UPointLightComponent>(Scene); Light->SetupAttachment(Apartment);
        Light->RegisterComponent(); Light->SetWorldLocation(P+FVector(25,15,244));
        Light->SetLightColor(FLinearColor(1.f,.88f,.72f)); Light->SetIntensity(2150); Light->SetAttenuationRadius(650); Light->SetCastShadows(false);
    }
}

void ATourPawn::BeginPlay(){
    Super::BeginPlay();
    FString Choice;
    FParse::Value(FCommandLine::Get(),TEXT("Apartment="),Choice);
    Studio=Choice==TEXT("K-27");
    BuildApartment();
    if(Rejected)return;
    Camera->SetRelativeLocation(FVector(0,0,UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled()?0:160));
    if(auto* PC=Cast<APlayerController>(GetController())){
        PC->SetInputMode(FInputModeGameOnly());
        PC->bShowMouseCursor=false;
    }
    Session=FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower);
    BaseUrl=TEXT("http://127.0.0.1:8080"); FParse::Value(FCommandLine::Get(),TEXT("TourServer="),BaseUrl);
    Started=FPlatformTime::Seconds();
    Queue.Add({TEXT("/api/sessions"),TEXT("id=")+Session+(Studio?TEXT("&apartment=K-27"):TEXT("&apartment=K-12"))});
    Visit(0);
}
void ATourPawn::UpdateSigns(){
    const bool InHeadset=UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled();
    for(auto& Sign : Signs) Sign->SetVisibility(InHeadset);
    if(!InHeadset) return;
    const FVector P=GetActorLocation();
    const FString Captions[]{TEXT("NEXT ROOM"),FString::Printf(TEXT("FINISH %d / 3"),Finish[Room]+1),TEXT("END / CONTACT")};
    for(int32 I=0;I<3;++I){
        const FVector At=P+GetActorRotation().RotateVector(FVector(90,(I-1)*47,185));
        Signs[I]->SetWorldLocation(At); Signs[I]->SetWorldRotation((P+FVector(0,0,160)-At).Rotation());
        Signs[I]->SetText(FText::FromString(Captions[I]));
    }
}
void ATourPawn::Visit(int32 Index){
    Room=Index; SetActorLocation(Studio?StudioNodes[Room]:Nodes[Room]); SetActorRotation(FRotator(0,Studio?StudioAngles[Room]:ViewAngles[Room],0));
    Camera->SetRelativeRotation(FRotator(-14,0,0)); UpdateSigns();
    Event(TEXT("ENTER_ROOM"),ActiveRoom(),TEXT(""));
}
FString ATourPawn::ActiveRoom() const{
    return Studio?StudioRooms[Room]:Rooms[Room];
}

bool ATourPawn::CanStand(const FVector& At) const{
    if(Studio){
        if(At.X < -357. || At.X > 497. || FMath::Abs(At.Y) > 257.)return false;
        if(At.X > 357. && At.X < 402. && FMath::Abs(At.Y) > 44.)return false;
        if(At.X >= 402. && FMath::Abs(At.Y) > 118.)return false;
    }else if(FMath::Abs(At.X)>427. || FMath::Abs(At.Y)>327.)return false;
    for(const auto& Box : Obstacles)if(Box.IsInside(FVector2D(At.X,At.Y)))return false;
    return true;
}

void ATourPawn::Walk(APlayerController* PC,float Delta){
    if(Closed || Rejected)return;
    const double Fwd=double(PC->IsInputKeyDown(EKeys::W))-double(PC->IsInputKeyDown(EKeys::S));
    const double Side=double(PC->IsInputKeyDown(EKeys::D))-double(PC->IsInputKeyDown(EKeys::A));
    if(Fwd==0 && Side==0)return;
    FVector Pos=GetActorLocation();
    const FVector Dir=(GetActorForwardVector()*Fwd+GetActorRightVector()*Side).GetSafeNormal();
    const double Distance=FMath::Min(Delta,.1f)*165.;
    const int32 Count=FMath::Max(1,FMath::CeilToInt(Distance/3.));
    const FVector Step=Dir*(Distance/Count);
    for(int32 I=0;I<Count;++I){
        if(CanStand(Pos+FVector(Step.X,0,0)))Pos.X+=Step.X;
        if(CanStand(Pos+FVector(0,Step.Y,0)))Pos.Y+=Step.Y;
    }
    SetActorLocation(Pos);
    int32 Next=Pos.X < -150 ? (Pos.Y >= 0 ? 3 : 0) : (Pos.Y >= 0 ? 2 : 1);
    if(Studio){
        if(Pos.X>=380)Next=4;
        else if(Pos.X< -165)Next=Pos.Y>=45 ? 3 : 0;
        else Next=Pos.X<65 && Pos.Y>=25 ? 2 : 1;
    }
    if(Next!=Room){
        Room=Next; UpdateSigns();
        Event(TEXT("ENTER_ROOM"),ActiveRoom(),TEXT(""));
    }
}

void ATourPawn::Event(const FString& Type,const FString& RoomId,const FString& FinishId){
    const int64 Seconds=(int64)(FPlatformTime::Seconds()-Started);
    Queue.Add({TEXT("/api/events"),FString::Printf(TEXT("session=%s&seq=%d&time=%lld&type=%s&room=%s&finish=%s"),*Session,++Sequence,Seconds,*Type,*RoomId,*FinishId)});
}
void ATourPawn::Act(int32 Action){
    if(Closed || Rejected)return;
    if(Action==0) Visit((Room+1)%(Studio?5:4));
    if(Action==1 && Floors.IsValidIndex(Room) && Floors[Room]){
        Finish[Room]=(Finish[Room]+1)%3; Paint(Floors[Room],(Studio?StudioFloor:Palette)[Finish[Room]]);
        for(auto* Wall : Walls[Room]){
            const bool FloorPiece=Studio && Wall->GetComponentLocation().Z<0;
            Paint(Wall,(FloorPiece?StudioFloor:(Studio?StudioWall:WallColors))[Finish[Room]]);
        }
        Event(TEXT("SELECT_FINISH"),ActiveRoom(),Studio?StudioCodes[Finish[Room]]:Finishes[Finish[Room]]); UpdateSigns();
    }
    if(Action==2){ Event(TEXT("END"),TEXT(""),TEXT("")); Closed=true; }
}
void ATourPawn::Pump(){
    if(Sending || Rejected || FPlatformTime::Seconds()<RetryAfter)return;
    if(Queue.IsEmpty()){
        if(Closed && !FormOpened){FormOpened=true; FPlatformProcess::LaunchURL(*(BaseUrl+(Studio?TEXT("/?apt=K-27&session="):TEXT("/?session="))+Session),nullptr,nullptr);}
        return;
    }
    auto Req=FHttpModule::Get().CreateRequest();
    Req->SetURL(BaseUrl+Queue[0].Path); Req->SetVerb(TEXT("POST")); Req->SetTimeout(5);
    Req->SetHeader(TEXT("Content-Type"),TEXT("application/x-www-form-urlencoded"));
    Req->SetContentAsString(Queue[0].Body); Sending=true;
    Req->OnProcessRequestComplete().BindWeakLambda(this,[this](FHttpRequestPtr,FHttpResponsePtr R,bool Ok){
        Sending=false; const int32 Code=Ok && R.IsValid()?R->GetResponseCode():0;
        if(Code>=200 && Code<300){Queue.RemoveAt(0); Notice.Reset();return;}
        if(Code>=400 && Code<500){Rejected=true;Notice=FString::Printf(TEXT("Запись отклонена (%d). Перезапустите тур."),Code);return;}
        Notice=TEXT("Нет связи. Откройте Запустить_сервер.command и оставьте тур открытым."); RetryAfter=FPlatformTime::Seconds()+2;
    });
    if(!Req->ProcessRequest()){Notice=TEXT("Нет связи. Повторяем отправку. Оставьте тур открытым."); Sending=false; RetryAfter=FPlatformTime::Seconds()+2;}
}
void ATourPawn::Tick(float Delta){
    Super::Tick(Delta); Pump(); auto* PC=Cast<APlayerController>(GetController()); if(!PC)return;
    const bool VR=UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled();
    if(!VR){
        float X,Y; PC->GetInputMouseDelta(X,Y);
        const double Turn=double(PC->IsInputKeyDown(EKeys::Right))-double(PC->IsInputKeyDown(EKeys::Left));
        AddActorWorldRotation(FRotator(0,X*.18+Turn*90.*Delta,0));
        Walk(PC,Delta);
        Camera->SetRelativeRotation(FRotator(FMath::Clamp(Camera->GetRelativeRotation().Pitch+Y*.18,-87.,87.),0,0));
    }
    if(PC->WasInputKeyJustPressed(EKeys::Escape)){PC->ConsoleCommand(TEXT("quit"));return;}
    if(PC->WasInputKeyJustPressed(EKeys::Tab)||PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom))Act(0);
    if(PC->WasInputKeyJustPressed(EKeys::F)||PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right))Act(1);
    if(PC->WasInputKeyJustPressed(EKeys::Enter))Act(2);
    int32 Target=-1;
    if(VR && !Closed){
        for(int32 I=0;I<Signs.Num();++I){
            const auto Dir=(Signs[I]->GetComponentLocation()-Camera->GetComponentLocation()).GetSafeNormal();
            if(FVector::DotProduct(Dir,Camera->GetForwardVector())>.994){Target=I;break;}
        }
        if(Target!=Gaze){Gaze=Target;Dwell=0;}
        if(Target>=0 && Dwell>=0){Dwell+=Delta;if(Dwell>=1.5){Act(Target);Dwell=-1;}}
    }
}

void ATourHUD::DrawHUD(){
    Super::DrawHUD();
    if(!Canvas || !PlayerOwner || UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled())return;
    const ATourPawn* P=Cast<ATourPawn>(PlayerOwner->GetPawn());
    if(!P)return;
    const FLinearColor Ink(.009,.009,.009,.76), Ivory(.99,.99,.99), Gold(.57,.53,.47);
    const float Width=Canvas->SizeX, Bottom=Canvas->SizeY-56.f;
    DrawRect(Ink,16,14,FMath::Min(Width-32.f,510.f),54);
    DrawRect(Gold,16,14,3,54);
    DrawText(FString::Printf(TEXT("%s   /   %s   /   %s"),P->Studio?TEXT("К-27"):TEXT("К-12"),P->Studio?StudioLabels[P->Room]:Names[P->Room],P->Studio?StudioNames[P->Finish[P->Room]]:Styles[P->Finish[P->Room]]),Ivory,34,26,GEngine->GetLargeFont(),1.f);
    DrawRect(Ink,0,Bottom,Width,56);
    FString Help=TEXT("WASD   Ходьба     Мышь   Обзор     Tab   Переход     F   Пол и стены     Return   Завершить     Esc   Выход");
    if(P->Closed) Help=P->FormOpened ? TEXT("Форма обращения открыта в браузере.     Esc   Выход") : TEXT("Сохраняем осмотр…");
    if(!P->Notice.IsEmpty()) Help=P->Notice;
    DrawText(Help,Ivory,24,Bottom+16,GEngine->GetMediumFont(),Width<940 ? .8f : 1.f);
}
