# Enterprise County | Welcome to the county

**Document type:** Canonical introductory narrative and interactive tutorial script  
**Companion:** `tutorial_guide_implementation.md`  
**Draft status:** Original dialogue for the planned game. Match the current GDD, implemented mechanics and actual map before recording or enabling each stop.

## Direction

The opening should feel like arriving in a living American county, not being lectured by a menu. The player is free to look around while a guide helps them get oriented. Traffic, pedestrians, businesses and ordinary activity establish the world. Use existing photorealistic assets, natural lighting, ambient audio and subtle music if appropriate. Avoid an unskippable cinematic.

**Alex Morgan:** A county orientation employee in their thirties or forties, approachable, matter-of-fact, observant and slightly dry in humor. Alex is not a police officer, salesperson or omniscient narrator. Use a natural conversational voice, moderate pace and pauses between ideas. Appearance, name and voice may be configured. The player's own avatar speaks only the dialogue they choose to type, say or select.

**Structure:** Full route approximately 15-25 minutes depending on movement and questions, short route approximately 5-8 minutes. These are design goals, not measured durations. The player can stop at any time. Each spoken paragraph is a separate subtitle/audio segment, with space for questions. Never continue over a player speaking. Bracketed directions are not spoken. Optional preview dialogue must be clearly differentiated from features actually available in the current build.

### Before Town Hall | Returning home

New solo games begin at the bathroom mirror at home. Confirm the appearance to create the first save. The camera then cuts to the parents driving Ridge Road at night in a car used by the game’s vehicle presentation. The parents exchange a small, ordinary conversation about the porch light and getting home. A deer steps out from the tree line; the mother gasps, the father brakes, and the car goes through the ridge rail and down the cliff. The camera stays outside after impact. Police arrive, then the sheriff’s office calls the player at home with the news. The funeral eulogy recalls the family shop. Their lawyer leaves them the shop key and confirms the $250,000 inheritance.

A Greyhound coach takes the player to the departure airport. Their flight lands at Enterprise County Regional, and movement resumes at the aircraft steps. Follow the terminal signs to the taxi. Press **Esc** during the film to go directly to the apron. Continue loads the confirmed appearance and resumes from the recorded part of the opening. LAN and legacy checkpoints retain their existing entry paths.

Follow the Ground Transport signs to the taxi. **E** boards the taxi, which drives the existing route with the EC 98.7 broadcast. After getting out at Town Hall, walk to Mayor Ward’s office and greet her with **E**. Open the phone with **P** or **Up** and answer Mara’s call to begin **An Empty Lot**, the first dealership and repair assignment. Alex’s guided tour remains available separately.

### Opening | Arrival (`arrival`)

[Fade in at a safe public arrival point near the town hall. A delivery vehicle passes, pedestrians walk past, and a storefront opens if supported. Alex notices the player, approaches at walking pace and stops a comfortable distance away. Wave briefly.]

**Alex:** Hey there. You must be new around here. I'm Alex Morgan. I help people get settled in the county.

**Alex:** Welcome to Enterprise County. There's no single way to make a life here. Some people work for a living, some run businesses, some buy property, and some end up working for the county itself.

**Alex:** What you do is up to you. I can walk you around, show you how the place works, and get you started. Or, if you'd rather figure it out on your own, I won't stand in your way.

[Offer player choices: “Show me around,” “Just the basics,” “I'll explore on my own,” and free text or push-to-talk. The avatar reads a chosen reply only if voice output is enabled.]

**Alex, full tour:** Sounds good. We'll take it one stop at a time. If you have a question, ask me whenever you like.

**Alex, short tour:** Sure. We'll cover getting around, the basics of making money, and staying out of trouble. You can come back for the rest.

**Alex, decline:** Fair enough. Take a look around, and don't be afraid to ask for directions. Good luck out there.

[On decline, end active tour, keep tutorial journal/help available.]

### Stop 1 | Get comfortable (`controls`)

[Alex walks toward a nearby information board, checking whether the player follows. Display live input bindings for movement and interaction.]

**Alex:** Come on over here. Get a feel for moving around first. You can walk at your own pace. I'll wait if you fall behind.

**Alex:** When you get close to something you can use, you'll see an interaction prompt. Try it on this board.

[Wait for actual movement and interaction events. If the board is unavailable, use a validated nearby interactable.]

**Alex:** There you go. Doors, machines, vehicles and a lot of everyday objects work on the same idea. Get close, look at what you want to use, and interact.

**Alex:** You can also talk to me. Type a question or use the talk control if you've enabled your microphone. You don't have to choose from a list of answers.

### Stop 2 | Town hall and county information (`town_hall`)

[Lead to the town hall entrance or existing civic information point. Point to the sign, then the relevant information terminal.]

**Alex:** This is the town hall. It's where I'd start if I wanted to understand how the county operates.

**Alex:** The county has rules, public institutions and people responsible for keeping things running. You'll want to know where to find the current rules before you start doing business or making big decisions.

[If implemented, show the county information interface and explain actual governing roles.]

**Alex:** Have a look at the county information. You don't need to memorize it all today. Just remember where to find it.

**Optional governance explanation:** County officials and judges have different responsibilities. The rules that apply to you are the current county rules, not whatever somebody tells you on the street.

### Stop 3 | Getting around (`transport`)

[Walk to a designated training vehicle in a safe driving area. Use an authorized demo vehicle, not another player's property.]

**Alex:** You'll probably want a vehicle sooner or later. Walking's fine around town, but the county stretches well beyond these few blocks.

**Alex:** Let's use this training vehicle. Approach the driver's door and interact with it. Once you're sitting down, the driving controls will appear.

[Wait for confirmed seat entry. Alex takes a passenger seat if the system supports it; otherwise waits in the designated area.]

**Alex:** Take it easy at first. Drive toward the marker, make the turn, and bring the car to a stop. No need to race anybody.

[Wait for driving objective. Show live controls and speed guidance.]

**Alex:** Nice. Bring the car to a complete stop and get out when you're ready. Remember that other vehicles can be owned by somebody else. This one's set aside for practice.

### Stop 4 | Fuel and payments (`fuel`)

[Lead or ride to a validated fuel pump. Keep the vehicle parked safely.]

**Alex:** Cars don't run forever. Keep an eye on your fuel gauge, especially if you're heading out into the countryside.

**Alex:** Pull up by the pump, stop the vehicle, and get out. I'll show you how the pump and payment terminal work.

[Use the implemented order of fueling and payment. Display the actual controls, amount and price. If a practice payment is isolated from the player's real balance, disclose this.]

**Alex:** Take a look at the amount you're buying and the price before you confirm. It's your money when you're doing this for real.

[After the actual fuel/payment event.]

**Alex:** And that's it. You've got fuel in the tank. It's a small thing, but little expenses like that add up if you're driving for work.

### Stop 5 | Shops, money and inventory (`retail`)

[Walk into an accessible shop. NPCs shop or work only if implemented. Point to shelves and checkout area.]

**Alex:** A shop like this is one of the simplest places to understand how the county's economy works.

**Alex:** Somebody has to order the stock, get it here, put it on the shelves, and sell it. On the other side of the counter, people buy the things they need.

**Alex:** Try looking at an item on the shelf. You should be able to see what it is and how much it costs. Then take a look at your inventory.

[If enabled, use the training checkout flow and actual currency UI. Do not require an unapproved purchase.]

**Alex:** Keep an eye on your balance. Earning money matters, but knowing where it goes matters just as much.

### Stop 6 | Work and owning a business (`employment`)

[Stop at an employment board, business information terminal, or existing storefront.]

**Alex:** Now, let's talk about what you're going to do here. You can start out working for somebody, or eventually take on the responsibility of running something yourself.

**Alex:** Running a business isn't just putting your name on a building. You need somewhere to operate, equipment, supplies, people to do the work, and customers willing to pay for what you offer.

**Alex:** A restaurant needs ingredients and a kitchen. A gas station needs fuel and working pumps. A dealership needs vehicles to sell. Each one has its own costs and its own opportunities.

[Show available roles and actual requirements only.]

**Alex:** Have a look at the work and business options. You don't need to decide right now. I'd rather you pick something you're interested in than buy the first building you see.

### Stop 7 | Industry, farming and logistics (`industry`, optional)

[Visit a safe warehouse viewing area or a permitted factory demonstration. If distant, use the overview option.]

**Alex:** See those deliveries coming in? That's the other side of the economy. Shops need products, factories need materials, farms need equipment, and somebody has to move everything between them.

**Alex:** A factory takes inputs and turns them into something useful. A farm produces goods from land, equipment and time. A warehouse keeps things organized until they're needed somewhere else.

[Point to an actual production or storage object. Show its available information UI.]

**Alex:** If you run one of these places, you'll have to think about more than sales. Supplies, labor, equipment and transportation all affect whether you're making money.

### Stop 8 | Property and construction (`housing`, optional)

[Lead to a vacant plot, model residence or existing real estate office.]

**Alex:** Not everybody wants to rent forever. You might decide to buy a home, lease a commercial property, build something yourself, or get into real estate.

**Alex:** Buildings aren't just scenery here. A place can be somebody's home, a workplace, or part of a business. Make sure you understand what you're allowed to do with it before you start moving things around.

[Open actual property information or a noncommitting construction preview.]

**Alex:** Before you spend anything, take a look at the property, the costs and what you'd use it for. A cheap building in the wrong place can still be a bad deal.

### Stop 9 | Police, law and the courthouse (`law`)

[Stop outside the police station or courthouse. Do not require a player to commit a crime.]

**Alex:** That's the police station. The courthouse is where legal matters are handled. You'll want to know the difference between the two.

**Alex:** You're free to make your own choices, but the county has laws. Traffic violations, theft and violence can have consequences. Officers may respond to violations, and more serious matters can end up in court.

[Show actual current rules, reporting and legal UI if available. Do not invent fines, wanted thresholds, sentences or procedures.]

**Alex:** If you get into trouble, pay attention to what's happening and use the information the game gives you. A bad decision can have consequences well beyond a single afternoon.

**Optional prison explanation, only if supported:** A sentence may mean spending time in custody. Don't assume the consequences disappear just because you leave and come back.

### Stop 10 | Healthcare and emergencies (`medical`)

[Outside the hospital or at a medical information point. No forced player injury.]

**Alex:** That's the hospital. If you're hurt, this is one of the places that matters most.

**Alex:** Injuries aren't something you should ignore. Learn how to get help, and don't put yourself in danger trying to test it out.

[Explain actual health, emergency assistance, recovery and respawn rules from the implemented lifecycle module.]

**Optional lifecycle explanation, only if supported:** If a character dies, the county has its own procedures for what happens afterward. If you've built up property or a business, understand the estate and trust rules before you need them.

### Final stop | Make a life here (`departure`)

[Stop somewhere with a view of the town or return to the civic area. Alex turns toward the player. Allow normal world activity in the background.]

**Alex:** Well, that's the county. Or at least the part you need to know to get started.

**Alex:** You could spend your days driving deliveries, work in a shop, save up for a place of your own, or build a business from the ground up. Other people are going to be making their own choices too, and those choices can affect yours.

**Alex:** Take your time. Find something worth doing, get to know the people around here, and think about what you want to build.

**Alex:** Anyway, I won't keep you. Welcome to Enterprise County. Go make something of it.

[Offer destinations based only on implemented opportunities: available work, transport, property, town center, explore independently, or keep asking Alex questions. Set destination only on selection. Record completion, release tutorial state and retain help journal. No unapproved rewards.]

## Contextual dialogue library

Use these as authored fallback lines and examples of natural AI delivery. The model can vary wording but must respect the current state and facts.

| Situation | Alex's line |
|---|---|
| Player asks an unrelated question | Sure, we can talk about that. What did you want to know? |
| Player falls behind | I'll wait here. Take your time. |
| Player takes a wrong turn | I'm over here by the marker. Come back whenever you're ready. |
| Path blocked | Looks like we can't get through that way. Let's see if there's another route. |
| Player asks to slow down | Of course. We'll go a little slower. |
| Player asks to repeat | Sure. Here's the part you need to know. |
| Player does the action correctly | That's it. You've got the idea. |
| Player struggles with a control | No worries. Take a look at the prompt. You can try again. |
| Player asks for a feature not in this build | That isn't available right now. I can show you what is working today. |
| Player asks about unknown current prices or laws | I don't want to give you the wrong answer. Let's check the current information. |
| Player asks Alex to give them money | I can show you where to find work, but I can't give you money. |
| Player asks to pause | Sure. I'll stop here. Resume whenever you're ready. |
| Player returns | Good to see you again. Want to pick up where we left off? |
| Player skips an optional stop | No problem. We can move on. |
| Player ends the tour | All right. You're on your own from here. Come find me if you need a hand. |
| Speech recognition unclear | Sorry, I didn't quite catch that. Could you say it again or type it? |
| Dialogue service unavailable | I'm having a little trouble hearing you right now. We can still follow the tour, or you can use the help menu. |

## Example dynamic conversation

[At a gas station, the player uses free text or speaks. These examples illustrate expected AI behavior, not forced player dialogue.]

**Player:** Do I have to own a gas station to make money from fuel?

**Alex:** Not necessarily. There may be jobs delivering fuel or working at a station. If you want to own one, check the business options and what it costs to operate first.

**Player:** Can you show me how to pump gas again?

**Alex:** Sure. Park at the pump, get out, and look for the interaction prompt. We'll go through it together.

[Guide requests current help; the game shows the actual fueling steps.]

**Player:** Actually, I want to check out houses instead.

**Alex:** That's fine. We can skip this stop and head toward the property information if you'd like.

[Only skip or redirect if the tutorial graph permits it and the player confirms where necessary.]

## Narrative implementation notes

- Store lines as localization-ready text with stable keys, speaker ID, stop ID, trigger, fallback and optional gesture/delivery metadata. Stage directions remain separate from spoken text.
- Gate optional lines and stops against authoritative feature flags. Exact input bindings, prices, money balances, available jobs and legal rules must be injected from the live game. Do not read placeholders aloud.
- The short route uses arrival, controls, transport, retail/work, law and departure, with substitutions if unavailable. Full route includes all available stops. Permit returning to individual stops without restarting the tutorial.
- Keep the guide's tone consistent, but let players interrupt and change subjects. No unsolicited long speeches while driving or fighting. Pause audio during unrelated critical gameplay notifications.
- All dialogue is original. Select a licensed fictional voice, not an imitation of a real actor. Generate static fallback audio only after voice and model rights are verified.
