#include "IslandGrid.h"
#include "Serialization/MemoryReader.h"

bool FIslandGrid::Read()
{
    TArray<uint8> Bytes;
    if (!FFileHelper::LoadFileToArray(Bytes, *(FPaths::ProjectContentDir()/TEXT("Local/Island.bin"))) ||
        Bytes.Num()<28 || FMemory::Memcmp(Bytes.GetData(),"EDN1",4)) return false;
    FMemoryReader In(Bytes);
    In.Seek(4);
    In << Width << Height << Left << Top << Step << Sea;
    if (Width<2 || Height<2 || Width>1024 || Height>1024 ||
        !(Step>0 && Step<100) || !FMath::IsFinite(Left+Top+Sea) ||
        Bytes.Num()!=28+Width*Height*9) return false;
    Heights.SetNum(Width*Height);
    Layers.SetNum(Heights.Num());
    Splits.SetNum(Heights.Num());
    for (int32 I=0; I<Heights.Num(); ++I)
    {
        FColor& C=Layers[I];
        In << Heights[I] << C.R << C.G << C.B << C.A;
        if (!FMath::IsFinite(Heights[I]) || C.R+C.G+C.B+C.A!=255) return false;
    }
    In.Serialize(Splits.GetData(),Splits.Num());
    return !In.IsError() && !Splits.ContainsByPredicate([](uint8 S){return S>1;});
}

float FIslandGrid::Ground(double X, double Y) const
{
    double U=(X-Left)/Step, V=(Y-Top)/Step;
    if (U<0 || U>Width-1 || V<0 || V>Height-1 || Heights.IsEmpty()) return 0;
    int32 Col=FMath::Min(Width-2,FMath::FloorToInt(U)), Row=FMath::Min(Height-2,FMath::FloorToInt(V));
    U-=Col;
    V-=Row;
    int32 I=Index(Col,Row);
    double A=Heights[I], B=Heights[I+1], C=Heights[I+Width], D=Heights[I+Width+1];
    if (Splits[I])
        return U+V<=1 ? A+U*(B-A)+V*(C-A) : D+(1-U)*(C-D)+(1-V)*(B-D);
    return U>V ? A+U*(B-A)+V*(D-B) : A+V*(C-A)+U*(D-C);
}
