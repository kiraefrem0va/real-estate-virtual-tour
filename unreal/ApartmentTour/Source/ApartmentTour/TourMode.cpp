#include "TourMode.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/PlayerController.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "InputCoreTypes.h"
#include "Engine/Canvas.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInterface.h"

namespace {
const TCHAR* Rooms[]{TEXT("hall"),TEXT("kitchen"),TEXT("bedroom"),TEXT("bath")};
const TCHAR* Names[]{TEXT("Прихожая"),TEXT("Кухня-гостиная"),TEXT("Спальня"),TEXT("Санузел")};
const TCHAR* Finishes[]{TEXT("light"),TEXT("wood"),TEXT("dark")};
const TCHAR* Styles[]{TEXT("Светлая"),TEXT("Дерево"),TEXT("Графит")};
const FLinearColor Palette[]{FLinearColor(.76,.72,.61), FLinearColor(.42,.20,.08), FLinearColor(.10,.12,.15)};
const FVector Nodes[]{FVector(-275,-205,0),FVector(80,-205,0),FVector(45,145,0),FVector(-275,145,0)};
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
    const FLinearColor Wall(.82,.78,.70), Oak(.36,.20,.10), Teal(.11,.30,.29), White(.87,.86,.80);
    // Plan in centimetres: 900 x 700. Interior axes x=-150 and y=0.
    Floors.Add(Block({-300,-175,-5},{300,350,10},Palette[0]));
    Floors.Add(Block({150,-175,-5},{600,350,10},Palette[0]));
    Floors.Add(Block({150,175,-5},{600,350,10},Palette[0]));
    Floors.Add(Block({-300,175,-5},{300,350,10},Palette[0]));
    Block({0,0,285},{900,700,10},White);
    Block({-450,0,140},{10,700,280},Wall); Block({450,0,140},{10,700,280},Wall);
    Block({0,350,140},{900,10,280},Wall); Block({0,-350,140},{900,10,280},Wall);
    for(double Y : {-300.,-45.,45.,300.}) Block({-150,Y,140},{10,90,280},Wall);
    Block({-400,0,140},{100,10,280},Wall); Block({-180,0,140},{120,10,280},Wall);
    Block({270,0,140},{360,10,280},Wall);
    Block({365,-180,44},{70,290,88},Oak); Block({365,-180,91},{74,294,6},White);
    Block({175,-300,24},{185,75,48},Teal); Block({175,-332,54},{185,12,60},Teal);
    Block({230,200,22},{160,210,44},Oak); Block({230,200,50},{154,202,18},White);
    Block({230,280,65},{105,38,12},Teal);
    Block({-347,270,24},{145,70,48},White); Block({-347,270,49},{125,53,4},Teal);
    Block({-397,-210,45},{56,130,90},Oak);
    // Фасады кухни, фартук и латунные ручки.
    const FLinearColor Brass(.48,.33,.13), Ink(.07,.10,.15), Glass(.43,.62,.75);
    for(int I=0;I<5;I++){
        double Y=-296.+58.*I;
        Block({328,Y,44},{4,56,85},Teal);
        Block({324,Y,75},{4,24,2},Brass);
        Block({422,Y,201},{38,56,75},White);
        Block({401,Y,171},{3,23,2},Brass);
    }
    Block({443,-180,126},{2,289,63},Glass);
    Block({360,-110,95},{48,68,3},Ink);
    Block({230,318,65},{170,9,130},Teal);
    for(double X : {115.,345.}){
        Block({X,288,31},{48,48,62},Oak);
        Block({X,288,79},{5,5,34},Brass);
        Block({X,288,105},{28,28,22},White);
    }
    // Оконные рамы, плинтусы и зеркало.
    for(double Y : {-343.,343.}){
        Block({0,Y,6},{890,4,12},White);
        Block({0,Y,270},{890,5,8},White);
    }
    for(double X : {230.,-300.}){
        Block({X,342,171},{126,5,132},Oak);
        Block({X,338,171},{116,4,122},Glass);
        Block({X,335,171},{4,3,121},White);
        Block({X,335,185},{116,3,4},White);
    }
    Block({-441,-210,164},{5,105,118},Brass);
    Block({-437,-210,164},{3,97,110},Glass);
    for(const FVector& P : Nodes){
        auto* Light=NewObject<UPointLightComponent>(Scene); Light->SetupAttachment(Apartment);
        Light->RegisterComponent(); Light->SetWorldLocation(P+FVector(25,15,244));
        Light->SetIntensity(2600); Light->SetAttenuationRadius(650); Light->SetCastShadows(false);
    }
    for(int32 I=0;I<3;++I){
        auto* Label=NewObject<UTextRenderComponent>(Scene); Label->SetupAttachment(Apartment);
        Label->RegisterComponent(); Label->SetWorldSize(9); Label->SetHorizontalAlignment(EHTA_Center);
        Label->SetTextRenderColor(FColor(255,235,170)); Signs.Add(Label);
    }
}
void ATourPawn::BeginPlay(){
    Super::BeginPlay(); BuildApartment();
    Camera->SetRelativeLocation(FVector(0,0,UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled()?0:160));
    Session=FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower);
    BaseUrl=TEXT("http://127.0.0.1:8080"); FParse::Value(FCommandLine::Get(),TEXT("TourServer="),BaseUrl);
    Started=FPlatformTime::Seconds();
    Queue.Add({TEXT("/api/sessions"),TEXT("id=")+Session+TEXT("&apartment=K-12")});
    Visit(0);
}
void ATourPawn::UpdateSigns(){
    const bool InHeadset=UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled();
    for(auto& Sign : Signs) Sign->SetVisibility(InHeadset);
    if(!InHeadset) return;
    const FVector P=Nodes[Room];
    const FString Captions[]{TEXT("NEXT ROOM"),FString::Printf(TEXT("FINISH %d / 3"),Finish[Room]+1),TEXT("END / CONTACT")};
    for(int32 I=0;I<3;++I){
        const FVector At=P+FVector(115,(I-1)*65,168);
        Signs[I]->SetWorldLocation(At); Signs[I]->SetWorldRotation((P+FVector(0,0,160)-At).Rotation());
        Signs[I]->SetText(FText::FromString(Captions[I]));
    }
}
void ATourPawn::Visit(int32 Index){
    Room=Index; SetActorLocation(Nodes[Room]); SetActorRotation(FRotator(0,Room==3 ? 115. : (Room==2 ? 26. : 0.),0));
    Camera->SetRelativeRotation(FRotator(-14,0,0)); UpdateSigns();
    Event(TEXT("ENTER_ROOM"),Rooms[Room],TEXT(""));
}
void ATourPawn::Event(const FString& Type,const FString& RoomId,const FString& FinishId){
    const int64 Seconds=(int64)(FPlatformTime::Seconds()-Started);
    Queue.Add({TEXT("/api/events"),FString::Printf(TEXT("session=%s&seq=%d&time=%lld&type=%s&room=%s&finish=%s"),*Session,++Sequence,Seconds,*Type,*RoomId,*FinishId)});
}
void ATourPawn::Act(int32 Action){
    if(Closed || Rejected)return;
    if(Action==0) Visit((Room+1)%4);
    if(Action==1){
        Finish[Room]=(Finish[Room]+1)%3; Paint(Floors[Room],Palette[Finish[Room]]);
        Event(TEXT("SELECT_FINISH"),Rooms[Room],Finishes[Finish[Room]]); UpdateSigns();
    }
    if(Action==2){ Event(TEXT("END"),TEXT(""),TEXT("")); Closed=true; }
}
void ATourPawn::Pump(){
    if(Sending || Rejected || FPlatformTime::Seconds()<RetryAfter)return;
    if(Queue.IsEmpty()){
        if(Closed && !FormOpened){FormOpened=true; FPlatformProcess::LaunchURL(*(BaseUrl+TEXT("/?session=")+Session),nullptr,nullptr);}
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
        Notice=TEXT("Нет связи. События ожидают отправки."); RetryAfter=FPlatformTime::Seconds()+2;
    });
    if(!Req->ProcessRequest()){Sending=false; RetryAfter=FPlatformTime::Seconds()+2;}
}
void ATourPawn::Tick(float Delta){
    Super::Tick(Delta); Pump(); auto* PC=Cast<APlayerController>(GetController()); if(!PC)return;
    const bool VR=UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled();
    if(!VR){
        float X,Y; PC->GetInputMouseDelta(X,Y);
        AddActorWorldRotation(FRotator(0,X*.18,0));
        Camera->SetRelativeRotation(FRotator(FMath::Clamp(Camera->GetRelativeRotation().Pitch+Y*.18,-75.,75.),0,0));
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
    const FLinearColor Ink(.018,.035,.063,.95), Ivory(.96,.92,.82), Gold(.71,.55,.31);
    const float Width=Canvas->SizeX, Bottom=Canvas->SizeY-56.f;
    DrawRect(Ink,0,0,Width,64);
    DrawRect(Gold,0,63,Width,1);
    DrawText(FString::Printf(TEXT("К–12     /     %s     •     %s"),Names[P->Room],Styles[P->Finish[P->Room]]),Ivory,24,19,GEngine->GetLargeFont(),1.f);
    DrawRect(Ink,0,Bottom,Width,56);
    FString Help=TEXT("Tab   Следующая комната       F   Отделка пола       Enter   Завершить осмотр       Esc   Выход");
    if(P->Closed) Help=P->FormOpened ? TEXT("Форма обращения открыта в браузере.     Esc   Выход") : TEXT("Сохраняем осмотр…");
    if(!P->Notice.IsEmpty()) Help=P->Notice;
    DrawText(Help,Ivory,24,Bottom+16,GEngine->GetMediumFont(),Width<940 ? .8f : 1.f);
}
