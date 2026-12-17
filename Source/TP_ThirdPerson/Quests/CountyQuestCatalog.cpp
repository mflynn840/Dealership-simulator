#include "Quests/CountyQuestCatalog.h"

#include "Quests/CountyQuestSubsystem.h"
#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

TArray<FText> UCountyQuestCatalog::Validate(const TSet<FName>& Contacts) const
{
	TArray<FText> Errors;
	TSet<FName> Ids;
	TSet<FName> VoiceIds;

	auto ValidateId = [&Errors, &Ids](FName Id, const FString& Title)
	{
		if (Id.IsNone() || Ids.Contains(Id) || Title.TrimStartAndEnd().IsEmpty())
		{
			Errors.Add(FText::FromString(FString::Printf(TEXT("Quest %s needs a unique ID and a title."), *Id.ToString())));
		}
		Ids.Add(Id);
	};
	auto ValidateLines = [&Errors, &Contacts, &VoiceIds](FName Id, FName Speaker, const FString& Text,
		const TArray<FCountyQuestLine>& FollowUp, FName VoiceId)
	{
		if (!Contacts.Contains(Speaker) || Text.TrimStartAndEnd().IsEmpty() || VoiceIds.Contains(VoiceId))
		{
			Errors.Add(FText::FromString(FString::Printf(TEXT("Quest %s needs a known contact, dialogue, and a unique voice ID."), *Id.ToString())));
		}
		VoiceIds.Add(VoiceId);
		for (const FCountyQuestLine& Line : FollowUp)
		{
			if (Line.VoiceId.IsNone() || VoiceIds.Contains(Line.VoiceId)
				|| (!Contacts.Contains(Line.Speaker) && Line.Speaker != TEXT("player"))
				|| Line.Text.TrimStartAndEnd().IsEmpty())
			{
				Errors.Add(FText::FromString(FString::Printf(TEXT("Quest %s has an invalid dialogue line %s."),
					*Id.ToString(), *Line.VoiceId.ToString())));
			}
			VoiceIds.Add(Line.VoiceId);
		}
	};
	auto ValidateChain = [&Errors, &ValidateId, &ValidateLines](const TArray<FCountyQuestChapter>& Chain)
	{
		for (const FCountyQuestChapter& Chapter : Chain)
		{
			ValidateId(Chapter.Id, Chapter.Title);
			ValidateLines(Chapter.Id, Chapter.Speaker, Chapter.Line, Chapter.FollowUp, Chapter.Id);
			if (Chapter.Objective.TrimStartAndEnd().IsEmpty() || !StaticEnum<ECountyQuestBusinessGate>()->IsValidEnumValue(
				static_cast<int64>(Chapter.Gate)))
			{
				Errors.Add(FText::FromString(FString::Printf(TEXT("Quest %s needs an objective and a valid business gate."),
					*Chapter.Id.ToString())));
			}
		}
	};
	ValidateChain(Dealership);
	ValidateChain(Underworld);
	for (const FCountySideQuest& Side : SideStories)
	{
		ValidateId(Side.Id, Side.Title);
		const FString Id = Side.Id.ToString();
		ValidateLines(Side.Id, Side.Start, Side.StartLine, Side.StartFollowUp, FName(*(Id + TEXT("_0"))));
		ValidateLines(Side.Id, Side.Middle, Side.MiddleLine, Side.MiddleFollowUp, FName(*(Id + TEXT("_1"))));
		ValidateLines(Side.Id, Side.End, Side.EndLine, Side.EndFollowUp, FName(*(Id + TEXT("_2"))));
	}
	if (Dealership.IsEmpty() && Underworld.IsEmpty() && SideStories.IsEmpty())
	{
		Errors.Add(NSLOCTEXT("CountyQuests", "EmptyCatalog", "The quest catalog contains no quests."));
	}
	return Errors;
}

#if WITH_EDITOR
EDataValidationResult UCountyQuestCatalog::IsDataValid(FDataValidationContext& Context) const
{
	const TArray<FText> Errors = Validate(UCountyQuestSubsystem::GetSandboxContactIds());
	for (const FText& Error : Errors)
	{
		Context.AddError(Error);
	}
	return Errors.IsEmpty() ? EDataValidationResult::Valid : EDataValidationResult::Invalid;
}
#endif
