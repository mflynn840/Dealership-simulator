# Enterprise County | Story overview

## Premise

The player arrives in Enterprise County with a key to Lot 01, an old family connection and enough credit to make one careful start. The county is shaped by ordinary decisions: who gets a fair price, whether a worker can rely on a schedule, whether a public record is accurate and whether a business answers after a sale.

The opening campaign asks the player to rebuild a small car dealership without losing sight of the people who use it. Each business milestone introduces a practical responsibility. The story then invites the player to bring a clear account of that work to Mayor Evelyn Ward and stay involved in the county's future.

Along the way, ten side stories follow residents solving modest problems together. A separate five-beat underworld story presents an offer built on secrecy and pressure; its central conflict is whether the player will support a truthful account of the harm caused. The story treats crime abstractly and avoids real-world operational detail.

## Main cast

| Character | Role | Motivation |
|---|---|---|
| Eleanor Hayes | Retired business owner | Wants local businesses to remain independent |
| Vincent Moretti | Wealthy developer | Wants control of the waterfront |
| Detective Mara Ellis | County detective | Wants a case she can prove in court |
| Leo Mercer | Young mechanic | Wants a better life for his family |
| Rosa Bell | Restaurant owner | Protects her employees and neighborhood |
| Adrian Cross | Criminal patron | Demands loyalty and treats people as disposable |
| Mayor Evelyn Ward | County mayor | Wants reelection and visible economic growth |
| Nora Blake | Architect | Dreams of designing homes along the lake |
| Jo | Dealership customer and returning neighbor | Needs dependable transportation and a fair chance to decide |
| Detective Ellis | County investigator | Values records that can be checked after the conversation |
| Dana | County radio host | Wants useful local information to reach people clearly |
| County Clerk | Public records contact | Keeps civic records accurate and accessible |
| Vale | Underworld contact | Tries to draw the player into a private promise |
| Reed | Former worker | Wants lost wages and events described truthfully |
| Alex Morgan | County orientation guide | Helps new arrivals understand the town at their own pace |

The current dealership cast anchors the first playable campaign. The wider game adds a distinct story for every business type and the future roles in the design catalog: retail, restaurant, fuel service, housing, construction, manufacturing, agriculture, cooperative production, a fictional materials studio, laundry, arcade, real estate, clinic, freight, wholesale, banking, utility service, repair, public safety, regional investigation, revenue review, emergency response, civic leadership, and court. Those arcs are authored in [`dialogue/campaigns/`](dialogue/campaigns/README.md), including roles not yet connected to gameplay.

## Story progression

1. **A key and an empty lot.** The clerk sends the player to Mara, who explains the promise behind Lot 01. The player buys the property, brings in a single vehicle and learns to inspect and price it honestly.
2. **A customer becomes a neighbor.** Jo tests the car, completes the first sale and returns with a small concern. Her sister's later purchase shows how a reliable shop can help someone take a morning-shift job.
3. **A business becomes a team.** The player opens the lot, sets prices, hires staff, advertises, improves the delivery bay and adjusts restock to protect cash flow. Ellis and Mara help turn mistakes into a repeatable process.
4. **A record becomes a civic conversation.** After the business reaches positive operating profit and can run through a handoff, the clerk prepares its public record. Mayor Ward asks the player to explain what the business contributed and stay present in county decisions.
5. **Small problems get solved together.** Ten optional stories connect bus information, a repaired cup, a radio hour, delivery access, a first work opportunity, an accessible seat, an archive photo, a community garden, a public statement and a postponed parade.
6. **A shortcut asks for silence.** Vale's offer leads to Reed's account, a confrontation, a statement at the county desk and a fictional custody ending. The player is asked to distinguish firsthand knowledge from rumor and to consider who bears the cost of a promise.

## Dialogue folder

The individual Markdown scripts are under [`dialogue/`](dialogue/README.md):

- [Dealership campaign](dialogue/dealership/): 26 chapters, including the Town Hall finale.
- [County side stories](dialogue/side-stories/): 10 optional quests, each with three conversations.
- [Underworld opening](dialogue/underworld/): five chapters.

Each script has a synopsis, gameplay objective and a complete recording transcript. Existing first-line IDs remain stable for compatibility with the current quest slice. New spoken lines have their own stable IDs. The recorder also reads the canonical [introductory tour script](../plan/tutorial/introductory_script.md).

The current implemented slice now has full Markdown transcripts for all 26 dealership chapters, all 10 side stories and all five underworld chapters. The interaction scripts cover the fixed orientation-guide lines, all 14 business mentor variants, the mentor's shared walkthrough, and all six county-radio segments. The cue sheet inventories each audio effect currently referenced by gameplay code. Every transcript and generated source WAV is kept in a reviewable source folder; see [`dialogue/README.md`](dialogue/README.md) for the local Qwen3-TTS recorder and Windows Editor import path.

## Story and runtime status

The current quest subsystem advances one authored line when a contact is used. The longer transcripts in `dialogue/` are the authored source for voice production; multi-line playback sequencing has not been connected to the Unreal quest subsystem. The local recorder produces one take per transcript line. New takes remain draft material until they are reviewed and imported in the Windows Unreal Editor.

The folder now contains both current campaign scripts and authored future campaign scripts. The future files are design and recording sources; they do not claim that the corresponding career systems, choices, persistence, or quest progression are implemented. Quest progress persistence, multiplayer quest state, and multi-line playback remain implementation gates.
