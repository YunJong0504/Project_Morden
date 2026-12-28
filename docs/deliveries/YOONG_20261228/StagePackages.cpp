#include "CoreMinimal.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#pragma push_macro("UE_INTERNAL")
#undef UE_INTERNAL
#define UE_INTERNAL
#include "Developer/AssetTools/Internal/AssetHeaderPatcher.h"
#pragma pop_macro("UE_INTERNAL")
static void MordenStagePackages()
{
 const FString Root = FPaths::ProjectSavedDir()/TEXT("organize");
 TArray<FString> Lines;
 FFileHelper::LoadFileToStringArray(Lines, *(Root/TEXT("moves.txt")));
 TMap<FString,FString> Redirect;
 for (auto& Line : Lines)
 {
   FString A,B;
   if (Line.Split(TEXT("|"),&A,&B)) Redirect.Add(A,B);
 }
 struct FStageContext : FAssetHeaderPatcher::FContext { using FContext::FContext; using FContext::FilePathsToPatchMap; }; FStageContext Context(Redirect,false); Context.FilePathsToPatchMap.Reset();
 FFileHelper::LoadFileToStringArray(Lines, *(Root/TEXT("jobs.txt")));
 TArray<FString> Report;
 for (auto& Line : Lines)
 {
   FString A,B;
   if (!Line.Split(TEXT("|"),&A,&B)) continue;
   IFileManager::Get().MakeDirectory(*FPaths::GetPath(B),true);
   Context.FilePathsToPatchMap.Add(A,B);
 }
 FAssetHeaderPatcher Patcher(Context);
 Patcher.PatchAsync().Wait();
 Report.Add(FString::FromInt(Patcher.GetPatchedFiles().Num()));
 Report.Add(FString::Printf(TEXT("Total %d"),Lines.Num()));
 FFileHelper::SaveStringArrayToFile(Report,*(Root/TEXT("report.txt")));
}
static FAutoConsoleCommand StagePackages(TEXT("MordenStagePackages"),TEXT("Stage packages"),FConsoleCommandDelegate::CreateStatic(&MordenStagePackages));
