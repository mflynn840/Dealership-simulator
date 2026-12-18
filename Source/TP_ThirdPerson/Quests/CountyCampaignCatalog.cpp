#include "Quests/CountyCampaignCatalog.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

TArray<FText> UCountyCampaignCatalog::Validate() const
{
	TArray<FText> Errors;
	TSet<FName> ChapterIds;
	TSet<FString> VoicePaths;
	TMap<FName, FString> CampaignTitles;
	if (Chapters.IsEmpty())
	{
		Errors.Add(NSLOCTEXT("CountyCampaigns", "EmptyCatalog", "The campaign catalog contains no chapters."));
	}
	for (const FCountyCampaignChapterDef& Chapter : Chapters)
	{
		const FString* PreviousTitle = CampaignTitles.Find(Chapter.CampaignId);
		if (Chapter.CampaignId.IsNone() || Chapter.ChapterId.IsNone() || ChapterIds.Contains(Chapter.ChapterId)
			|| Chapter.CampaignTitle.TrimStartAndEnd().IsEmpty() || Chapter.ChapterTitle.TrimStartAndEnd().IsEmpty()
			|| Chapter.ContactName.TrimStartAndEnd().IsEmpty() || Chapter.Location.TrimStartAndEnd().IsEmpty()
			|| Chapter.Objective.TrimStartAndEnd().IsEmpty() || Chapter.ChoiceA.TrimStartAndEnd().IsEmpty()
			|| Chapter.ChoiceB.TrimStartAndEnd().IsEmpty() || Chapter.ChoiceA.Equals(Chapter.ChoiceB, ESearchCase::IgnoreCase)
			|| Chapter.ConsequenceSummary.TrimStartAndEnd().IsEmpty() || Chapter.RequiredLoops < 1
			|| (PreviousTitle && *PreviousTitle != Chapter.CampaignTitle)
			|| !StaticEnum<ECountyCampaignDomain>()->IsValidEnumValue(static_cast<int64>(Chapter.Domain))
			|| !StaticEnum<ECountyBusinessType>()->IsValidEnumValue(static_cast<int64>(Chapter.BusinessType))
			|| Chapter.Dialogue.IsEmpty())
		{
			Errors.Add(FText::FromString(FString::Printf(TEXT("Invalid campaign chapter %s."), *Chapter.ChapterId.ToString())));
		}
		ChapterIds.Add(Chapter.ChapterId);
		CampaignTitles.FindOrAdd(Chapter.CampaignId) = Chapter.CampaignTitle;
		for (const FCountyQuestLine& Line : Chapter.Dialogue)
		{
			const FString VoicePath = Line.VoiceId.ToString().ToLower().Replace(TEXT("-"), TEXT("_"));
			if (Line.VoiceId.IsNone() || VoicePaths.Contains(VoicePath) || Line.Speaker.IsNone()
				|| Line.Text.TrimStartAndEnd().IsEmpty())
			{
				Errors.Add(FText::FromString(FString::Printf(TEXT("Invalid dialogue line %s in chapter %s."),
					*Line.VoiceId.ToString(), *Chapter.ChapterId.ToString())));
			}
			VoicePaths.Add(VoicePath);
		}
	}
	return Errors;
}

#if WITH_EDITOR
EDataValidationResult UCountyCampaignCatalog::IsDataValid(FDataValidationContext& Context) const
{
	const TArray<FText> Errors = Validate();
	for (const FText& Error : Errors)
	{
		Context.AddError(Error);
	}
	return Errors.IsEmpty() ? EDataValidationResult::Valid : EDataValidationResult::Invalid;
}
#endif
