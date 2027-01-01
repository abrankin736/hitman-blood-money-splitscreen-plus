# Hitman: Blood Money - Split Screen Plus

Play Hitman: Blood Money with up to 4 players on one PC. Everybody is a 47 of his own, with his own view, camera, controller, map and inventory, in one running copy of the game.

![Four players in A New Life, each in his own quarter of the screen](docs/pictures/four-players.jpg)

- **Every mission** for 1 to 4 players, with guards that treat each player as the original treats its one 47
- **Contracts**, a competitive mode: a random target, a given method, and an escape the others try to stop
- **Enhancements** that also help when you play alone: every screen resolution, menus and display that grow with it, repaired faults of the original game, and more

No networking. The game's own files are not changed, and you need your own copy of the game.

| Read on | |
|---|---|
| [Install](#install) | [Controls](#controls) |
| [Options](#options) | [Contracts](#contracts) |
| [What the team shares](#what-the-team-shares) | [Problems](#problems) |

## Install

**Only for the Steam version** (app 6860, build `blood-build3-20060601-26089`). On any other build the mod does nothing.

1. Download the zip from [Releases](https://github.com/abrankin736/hitman-blood-money-splitscreen-plus/releases/latest), unzip the whole folder and close the game.
2. Double-click `Install split screen.bat`. It finds the game, asks whether to copy your saves to a second folder in Documents first (Enter: yes), and adds three files.
3. In Steam: the game > Properties > Controller > **Disable Steam Input**. Otherwise all controllers may move player 1.
4. Start the game from Steam as always. Everything is chosen under Options, in the main menu or the pause menu.

When there is a newer version, the main menu says so. To update, download it and run its install file again; your options stay.
`Remove split screen.bat` takes the three files out again; your saves are not touched.
The package needs a graphics driver with Vulkan 1.4, see [Problems](#problems). How to make a package from this repository: [docs/BUILDING.md](docs/BUILDING.md).

### Steam Deck and Linux

The mod runs on a Steam Deck (reported on 30 December 2026). Several controllers have not been tried there yet. The mod reads FLAC, MP3 and WAV music by itself there; the other formats depend on Proton. Reports are welcome.

1. Start the game once without the mod, so that Proton sets it up. Then change to desktop mode, download the zip there and extract the whole folder.
2. Double-click `Steam Deck.sh` and choose **Execute**. It finds the game (SD card too), asks whether to copy your saves first, and adds two files. Answer its questions with y or n and Enter; the STEAM button held with X brings up a keyboard. The `.bat` files are for Windows only.
3. In Steam: the game > Properties > General > Launch options, put in this line. Without it the game runs without the mod.

   ```
   WINEDLLOVERRIDES="dinput8=n,b" %command%
   ```

   If another mod already uses `dinput8.dll`, the script shows a slightly different line: use that one.
4. Leave Steam Input **on** here: the Deck's own buttons need it. Choose the controller layout "Gamepad".

To update, run the script of the new package. To take the mod out, run it once more, answer n to the update and y to "Remove the mod?", and empty the launch options.

## Controls

Player 1 can use keyboard and mouse. Everybody else presses a button on a controller to take it. The names are those of an Xbox controller; on a PlayStation one A, B, X, Y are cross, circle, square, triangle.

| Button | In the game |
|---|---|
| Left stick, right stick | walk (all the way = run), look |
| Right trigger, right bumper | shoot or hit, reload |
| Left trigger | sneak |
| A, held | use what is offered; list of everything that can be done |
| B, held | pick up; list of what lies here |
| X, held | draw or put away the weapon; inventory (D-pad left or right chooses, letting go takes; the rifle case is unpacked) |
| Y | drop |
| D-pad left or right | second use of the item, such as the scope |
| D-pad up, down | zoom |
| Left stick held down, right stick pressed | throw; first person (with several players the view changes when the stick is let go) |
| Left bumper | map (left stick moves, right stick or triggers zoom, D-pad or X changes the floor, A leaves a mark, Y shows the legend, B closes). Keyboard and mouse: W A S D or dragging moves, wheel zooms, right click marks, L legend, Esc closes |
| Right stick held in (keyboard: F or middle mouse button) | point at something: a mark in your colour for eight seconds, for everybody |
| Start or A while you are dead (keyboard: Esc) | cuts the death scene short; Start also ends the last stand once nobody is left to help |
| Left bumper held and left stick left or right (keyboard: Z or C held) | lean around a corner, if "Lean around corners" is on |
| A or Start (keyboard: Esc) in a scene | ends it, for whoever is in it. Also with Agent Smith in Flatline, where the original has no such button |
| Start, Back | pause menu, briefing. Everybody can pause; the screen says who did it |
| Both sticks pressed in for a second (keyboard: F9) | everybody comes to player 1, if somebody is stuck or fell off the map |
| View and Menu held for a second (keyboard: F8) | give out the controllers anew: everybody presses a button in turn |

Controllers can be plugged in, unplugged and swapped at any time. A mission asks by itself if a player has none yet.

## Options

The mod adds three pages to the game's own Options menu, each with smaller pages below it. They look like the game's own pages, stay sharp at every size, and a line at the bottom says what the chosen option does. Keyboard, mouse and every player's controller work in them. "Cancel", B or Esc puts back what was changed on a page.

| The page "Split screen" | The look of a player |
|---|---|
| ![The game's options in the main menu, with the seven entries of the mod](docs/pictures/options.jpg) | ![Page with the theme, one colour for everything and each part by itself](docs/pictures/suit-colours.jpg) |

### Split screen

| Option | At first | What it does |
|---|---|---|
| Players (needs restart) | 4 | 1 to 4, from the next start of a mission |
| Player 1 controls | Keyboard and mouse | or a controller; then player 1 presses a button first. With one player both always work |
| Names and colours | | a page of its own, see below |

"Player statistics" shows what everybody has done in all missions so far.

**Names and colours**

![Four players as Pac-Man, Mario, Joker and Sonic](docs/pictures/themes.jpg)

| Option | At first | What it does |
|---|---|---|
| Name of each player | Player 1 to 4 | shown over the head, on the map and on the results page. Both can be switched off |
| Colours of each player | One colour | a page with a theme, one colour for everything, or each part by itself: jacket, trousers, shirt, tie, belt, gloves, shoes, skin, hat, glasses, watch and buckle, eyes, eyebrows, lips, barcode and hair (47 has none, but the Randomiser can give him another body). 36 ready colours, or any other by three sliders or its hex code (typed, or pasted with Ctrl+V). 47 himself turns beside the lists in your colours, in a mission and in the main menu; turn him with the right stick or by dragging him with the mouse. Also: a random look, the look of another player, eight places for your own looks, and undo. The name takes the main colour |
| Team theme | off | gives all four players looks that belong together: Sonic, Mario, Shrek, Turtles, Ghosts, Neon or Noir. Their own colours come back when it is off |
| Skin colours | on | off: everybody keeps the original skin, whatever the theme says |
| Disguise colours | Original | or Tinted (the uniform takes on a little of the player's colour) or Full (each part of the uniform in the player's colours). Only on players, never on the people whose clothes they are |
| Gloves and shoes in player colour | on | counts for "one colour" |

There are 44 themes, from games (Sonic, Mario, Pac-Man, Crash Bandicoot), films and series (Shrek, Batman, the Turtles) and plain ones (Black and gold, Ocean, Neon). They are colours only and change nothing about how guards see you. The white suit of Requiem is coloured too. You get the colour you choose, with the folds and the weave of the cloth. Some missions tint the whole picture, which makes light colours paler (see "Colour correction").

**Team rules**

| Option | At first | What it does |
|---|---|---|
| Revives per player | Unlimited | how often each player can be revived in one mission. To revive, stand beside the player and press or hold the action button |
| Mission fails | If anyone dies | or "If everyone dies": the dead watch the others, the action button switches between them |
| Slow motion when down | off | as in the game with one player; it slows everybody down |
| All players needed at exit | off | nobody can leave until all are within 10 m of whoever presses "Escape" |
| Friendly fire | on | off: the others' shots and explosions do nothing to a player; his own bomb still does |
| Own loadout for each player | off | before a mission everybody chooses weapons, upgrades and equipment, all at once, see [Loadout](#loadout) |
| Own money for each player | off | everybody has a bank of their own, gets a full mission's pay and buys with it. Player 1's bank is the money in your profile, the others begin with as much as player 1 has. Hints and bribes are paid by all together. Needs "Own loadout for each player" |
| Own money: mission pay | by own rating | "By own rating": each player gets what the game would have paid them alone: the objectives, the bonus for their own rating, less their own costs (suit or weapons left behind, bystanders and police killed). "The same for all": everybody gets the whole pay of the team |
| Own upgrades for each player | off | what somebody buys on the loadout page is theirs alone, the others pay for their own. What was bought before stays everybody's. Switched off again, everything is for everybody. Needs "Own loadout for each player" |
| Players bump into each other | off | on: nobody walks through another player any more; a player who is down can still be reached |
| One warning guard per player | on | the guard who tells you off first comes for each player, not only for one |
| Guards split up | on | guards who fight spread over the players |

**Views**

| Option | At first | What it does |
|---|---|---|
| Cutscenes only for one player | on | a scene in the middle of a mission plays only for whoever sets it off. Scenes at the start and the end are for everybody |
| Screen with 2 players | Side by side | or "Top and bottom" |
| Empty view with 3 players | Live map | the fourth quarter shows the map with everybody on it, or stays black |

| Three players: the live map fills the empty quarter | The inventory opens in your own view, the others play on |
|---|---|
| ![Three players and a map with all of them on it](docs/pictures/three-players-live-map.jpg) | ![Four players with their inventories open, each with the buttons of his own controller](docs/pictures/inventory.jpg) |

Everybody has a map of his own, with all players on it, the floors and a legend:

![Four players: two have their maps open, one of them with the legend](docs/pictures/map.jpg)

The pause menu is for everybody and led by whoever paused:

![Pause menu with health, rank and controller of four players](docs/pictures/pause.jpg)

![Mission failed with four players: what became of each of them and where](docs/pictures/failed.jpg)

### Controllers

Vibration for each player and giving out the controllers anew, with two pages below it: "Controller buttons" and "Look settings" (speed, inverted look). They count with two or more players; alone, the game reads its own controls.

### Game modes

Two pages: Contracts and Randomiser.

#### Contracts

| Option | At first | What it does |
|---|---|---|
| Contracts mode | off | switches it on, also in the middle of a mission |
| Type | Kill and escape | or First to kill, or Elusive target |
| Keep the map | off | the map does not start again between two targets, whatever the type |
| Any method counts | off | no method is given, every kill of the target counts |
| Show last seen (Elusive target) | off | tells in which part of the map the target was last seen, renewed once a minute |
| Own target for each player | off | everybody hunts somebody else, with a method of their own |
| Random starting places | Off | everybody starts somewhere else. Public areas: only where your suit is allowed. In disguise: in a restricted area, wearing clothes that are allowed there. Anywhere: restricted areas in your suit as well |

**Special rounds** (page of its own, off at first): at random, every round, or every 2nd, 3rd or 5th round. Each kind can be switched off. The map starts again before and after one, even with "Keep the map".

![A contract with three players: player 2 was taken down and is back in three seconds, the arrows point to the target](docs/pictures/contract.jpg)

| Special round | What is different |
|---|---|
| Zombies | everyone in the mission is a zombie, and any method counts |
| Double points | everything counts twice |
| Lucky dip | random weapons for everyone |
| One hit | any hit takes a player down |
| Silent | the kill only counts if no living witness saw it |
| Blackout | no map, no names and no marker, only a description of the target |
| Identical | all players wear the same clothes, without names |
| No guns | any method counts, except guns |
| Open season | players can always hurt each other, and taking one down brings a point |

**Points**

| Option | At first | What it does |
|---|---|---|
| Points to win | 10 | 1 to 20 |
| Given method | 2 points | 1 to 5 |
| Any other method | 1 point | -1 to 3 |
| Escape with the top rank | +1 point | up to 3 more |
| Stop the marked player | 1 point | up to 3 |

**Allowed methods**

| Option | At first | What it does |
|---|---|---|
| The eight methods | all on | which ways of killing can be asked for |
| Any method after | 5 minutes | 1 to 20 minutes |

#### Randomiser

(One to four players.)

Switched on, "Randomiser" stands at the top of the list of missions and starts a mission by lot. Every mission comes once before one comes again. Kill the
targets and reach an exit. The targets have the game's red mark on the map, and their names stand on the page of infos in the briefing.
The results page comes as usual, but money, bribes, notoriety and the story's progress stay as they were.

![A woman in white stands where one of the two guards at the hospital's gate was](docs/pictures/randomiser.jpg)

| Option | At first | What it does |
|---|---|---|
| Randomiser in the mission list | off | adds the entry |
| All boxes on or off | | sets all the boxes below at once; "Targets" stays as it is |
| Targets | One to three | how many people are drawn as targets, or the original ones. The objectives on the info page name them, and each gets its tick |
| Starting place | on | each player begins somewhere else, in clothes that are allowed there |
| Your weapons | on | weapons are drawn for everybody. Everybody gets a pistol, a second gun that fits under the suit, a large one and a weapon for close range, all in the inventory. Off: you choose on the briefing's pages |
| Upgrades on them | on | each of these guns comes with up to four of the new upgrades; taking it in the hand tells which |
| Upgrades on guns you find | on | every gun you pick up has upgrades as well, not only the drawn ones |
| Upgrades on items | on | three upgrades for your things as well, drawn by lot: vests, coins, lock picks, mines, health items. They are listed in the corner when the mission begins |
| Wacky upgrades among them | off | one of the wacky upgrades may be among them; its name is shown in purple |
| Something wacky for the whole level | off | one thing for everybody in each run: big heads, tiny 47s, low gravity, everybody armed, slow head shots or shared pain. Its name is shown in purple at the start |
| Looks of everybody | on | everybody looks like somebody else of the mission, the original targets too. Clothes you take are the ones you see |
| 47's body | off | each player has the body of somebody from the mission, man or woman. Guards still see 47 in his suit; in a disguise you look as always |
| 47's body in disguises | off | the same person in a disguise as well. What you put on still counts, whatever you look like |
| 47 among the people | off | a few people, up to twelve, look like 47 in their own clothes: a waiter like 47 as a waiter |
| Who people are | off | some civilians become guards, with a gun and all that belongs to it, and some guards civilians. Only people without a part of their own in the mission; whoever searches people or minds a gate stays as he is. You cannot tell by the clothes |
| Ways of moving | on | how people walk and stand, men's and women's, is shuffled among everybody |
| Weapons of people | on | whoever carries a gun gets one of 22 kinds instead, from pistol to sniper rifle. The agency's weapons, the tranquilizer rifle and the Mausers of Curtains Down are not drawn |
| Guns lying around | on | where a gun lies there is another one |
| Melee weapons lying around | on | where a knife, a hammer or the like lies there is another one. Only those the mission has the movements for, so the choice is small: one to six kinds, and none lie around in Flatline and A House of Cards |
| Randomise normal missions too | off | every mission in the list is randomised, not only the entry RANDOMISER. Leave it off to play the missions as they are |
| First and last mission too | off | Death of a Showman and Requiem are drawn as well |
| When everyone dies | Try again | the same mission with everything as it was, or another one |
| On restart | Everything the same | or drawn anew: the mission stays, targets, looks, weapons and starting places are others after each restart |
| After a mission | Mission list | or the next mission at once |
| Run number | | type a number to play that run. The same number gives the same mission, targets, looks and weapons |

**Sounds** (a page of its own below the others)

| Option | At first | What it does |
|---|---|---|
| Music | Same mood | Same mood: calm stays calm and alarm stays alarm, with the title music among the calm pieces. Anything: all mixed, calm music in a shoot-out too. Songs that belong to a place stay |
| Sounds of guns | on | every gun sounds like another one of the mission, silenced ones like silenced ones |
| Voices | on | everybody speaks with the voice of somebody else of the mission, men's and women's mixed. Conversations and phone calls stay as they are |
| What people say | off | any remark at any moment. Funny, but you no longer hear whether a guard has noticed you |
| Other sounds | Same kind | pain, hits, steps, doors, things, animals. "Same kind": a cry stays a cry, only another one. "Anything": all mixed. Speech, music and scenes stay |
| Every sound can be any other | off | a shot can be a voice line, a voice line a door, a step a dog. It takes the place of the boxes for guns, voices and other sounds. Conversations and scenes take as long as always, and the words on the screen stay right |
| Guns and explosions, Voice lines, Steps and clothes, Hits and cries, Doors and things, Animals, Background, Menus and display | on | what takes part in it. A kind without its box keeps its own sounds, and nothing else gets them. Cutscenes count as voice lines; one that is a single recording changes as a whole. "Background": wind, engines, crowds. Music never becomes something else, and nothing else becomes music: with "Music" on, a song in a club or on a radio becomes another piece of music |
| Drawn | Every time anew | or once for the mission, so that a gun keeps its new sound |

### Enhancements

| Option | At first | What it does |
|---|---|---|
| Check for updates | on | asks GitHub once at the start of the game whether there is a newer version, and says so in the main menu. Nothing is downloaded, nothing about you is sent |

**Picture**

| Option | At first | What it does |
|---|---|---|
| Simpler shadows | off | faster: with three or four views bodies cast no shadows on themselves once the game falls below 50 frames per second |
| Simpler distant models | off | faster: the game's simpler models are taken from a shorter distance in small views |
| Full detail for people far away | off | people keep their finest model at any distance; the original changes to simpler ones after a few steps. Costs speed, most of all with several views |
| Sharp distant surfaces | on | floors and walls stay sharp far away. The game can do it but leaves it switched off |
| Brightness, Contrast, Colour strength | 100 % | of the level, the same for all players. The menus and the display stay as they are |
| Sharpness | Original | clearer edges and surfaces: Low, Medium or High |
| More blood marks | off | about twice as many stay |
| Field of view | Original | how much you see to the left and right, from 70 to 110 degrees across the whole picture (the game: 86). Scopes, binoculars and cutscenes stay as they are |
| Bodies falling at once | 24 | how many people can fall loosely at the same moment. The game stops at 12, after that they only play an animation |

**Effects** (each one original, half or off; they need "Post filters" in the game's own graphics options. While the game is paused its own dark background covers the picture, so the change is seen after "Resume game")

| Option | At first | What it does |
|---|---|---|
| Red death screen | on | off: no red, smeared picture while a player goes down |
| Colour correction | Original | the tint of a mission and of its areas. Fades and the red death screen stay |
| Glow | Original | bright things shine over their edges (bloom) |
| Film grain | Original | fine noise over the picture |
| Distance blur | Original | things far away are soft |
| Motion blur | Original | traces of the picture before, such as when 47 is hurt or drugged |
| Glare | Original | light places dazzle, such as the snow in You Better Watch Out |
| Colour fringes | Original | red, green and blue stand slightly apart |

![The same room in The Murder of Crows six times: original, and with single effects off](docs/pictures/effects.jpg)

**Menus and display**

| Option | At first | What it does |
|---|---|---|
| Show current rank | on | the rank so far, by the game's own rule, above each player's health |
| Explain rank changes | on | when the rank changes, the reason stands above it for a few seconds, such as "Caught on camera" or "Seen by a witness" |
| Mission timer | off | how long you have been in the mission, by the game's own clock, so pauses do not count. Once for all, or in every view |
| Menu size | Scaled to screen | or Large, Largest, or Original for the game's own size |
| Full screen briefing, weapons | on | the briefing and the pages for weapons and upgrades fill the height of the screen. They have new backgrounds, icons and lettering, drawn after the originals for wide screens and high resolutions, and the briefing's lists and texts are as wide as the shape of the screen allows, from 5:4 to 32:9. A change counts from the next level on. Off: the original pages of 640x480 |
| New results pages | on | what every player did, their noise, violence and rating, and the money, on pages of one style. Off: the pages of the original |
| New display and menus | on | health, notoriety, compass, weapon and buttons, drawn new and sharp after the originals. The buttons are those of the controller each player holds, also when they have been reassigned. With several players the inventory in each view has a sign for each thing (one player has the original's window, drawn sharp, with its turning things, all of them in the picture on wide screens too), and the pause menu is one page with a line for each player, led by whoever paused (one player has the layout of the original). "Mission failed" is the same page and says for each player how and where he died. Options, saving, loading, questions and profiles keep the game's windows and have the sign of the button in front of "Back", "Cancel" and the answer that is chosen; a profile's name can be written with a controller, letter by letter, and the page of bribes looks like the results. Every page takes mouse, keyboard and controller. Crosshair, mouse pointer and the insides of all rifle scopes are round and sharp at any resolution, the picture of security cameras has a finer grain, the loading screen fills wide screens without being stretched, and the main menu has nine missions in its list and its name drawn sharp, without Eidos Online. The map is a page of our own for every size of view, with its signs drawn sharp: it zooms by itself so that everybody is seen, says on which floor the others are, and everybody can leave a mark in his colour that the others see on their maps and in their views. With two players, and on very wide screens, scopes and binoculars are fitted so that they are seen whole. The main menu changes the next time it is loaded. Off: as in the original |
| Button signs | by controller | which controller the pictures of the buttons show: Xbox, PlayStation, Nintendo or Steam Deck. By controller: as the one each player holds, on a Steam Deck its own |
| In-game display size | Scaled to screen | the same for health, weapon, compass and prompts |
| Small map in the corner | off | a small map in the lower right of your view while you play, with the players and their marks. Needs "New display and menus" |
| Keep names apart | on | names of players who stand close together are stacked, over their heads and on the map |

![The briefing over the whole screen, with the target in the middle and his details beside him](docs/pictures/briefing.jpg)

![Two players at the loadout page, one of them with the upgrades of a rifle](docs/pictures/upgrades.jpg)

**Gameplay**

| Option | At first | What it does |
|---|---|---|
| Inventory without pausing | on | with two or more players: a list in your own part of the screen; the others play on |
| Skip cutscenes | off | videos do not start at all, from the logos to the end of a mission. Scenes played by the game itself end as soon as they begin, and so do conversations of 47 and, in Flatline, the injection, the call to Diana and waking Agent Smith up. Without this option A, Start or Esc ends each of them |
| Skip start-up videos | off | the game goes straight to the profiles: no logos, no intro, no copyright page |
| Lean around corners | off | cut from the original, whose level files still have both movements: 47 bends out to one side and the camera goes along, in first person too. Guards look at his head, as always, so they can see him as soon as it is out. Not while he sneaks, walks or drags somebody |
| The albino disarms bombs | off | never worked in the original, though its script, the pick-up and the message "Remote bomb disarmed" are all there: in the last fight of Amendment XXV the albino runs to a remote bomb he can see and takes it, so it can no longer be set off. The words are on the briefing's page of infos, as with all the game's messages |
| Save after every mission | on | the game saves by itself instead of asking, then opens the list of missions, without the hideout. The three profiles before it are kept beside it (`Profile.bak1` is the newest). If it cannot save, the game says so and asks as before |
| Quick wire and syringe | off | the short attack that the game uses on stairs and near walls is used everywhere. Somebody who sits, lies or is unconscious is not affected |

![Four players lean to the left, each in his own view](docs/pictures/lean.jpg)

**Music** (see [Your own music](#your-own-music))

| Option | At first | What it does |
|---|---|---|
| Music | Game only | Mixed: whenever music begins, chance decides between the game's and yours. Mine only: yours wherever you have some |
| Volume of my music | 100 % | from 25 to 200 %, on top of the game's own music volume |
| Play songs to the end | off | your alarm music is not cut off when the alarm is over: the song plays to its end, then calm music follows. An alarm still begins at once. Parts of one file with the same mood play one after the other |
| Unused music | off | music that lies in the game's files and is never played: a calm piece in most missions, a faster sniper loop in Death of a Showman, and two other openings of the main theme. The main menu then takes turns between Ave Maria, the theme and these two |
| Listen to music | | a list of your own tracks and the unused pieces: choose one to hear it right there, with every setting of "Music". Every track can be switched on or off, or all at once; one that is off is never picked, its file stays |

**Resolutions:** Graphics > Render options > Screen resolution lists every size your graphics driver offers. The game alone only knows 16 sizes from 2006.

### Weapons and upgrades

| Option | At first | What it does |
|---|---|---|
| Random loadout | off | Contracts only, or Always: everybody starts with a pistol, another gun that fits under the suit, a two-handed weapon and, where the mission has one, a close-range weapon, all drawn for them. Fiber wire, syringes and the rest stay as they are. Your own choice stays saved. Drawn weapons are not added to your collection |
| All weapons in random loadout | off | draws from every weapon the mission has: rifles, shotguns, sniper rifles, all pistols and larger melee weapons. The two-handed one too is among your things and only seen once you take it out |
| More upgrades | on | the new upgrades and equipment stand behind the game's own on its upgrade pages, playing alone or with several players who share one loadout: what is fitted there is everybody's. With "Own loadout for each player" everybody has all of them in their own column anyway |
| All upgrades available | as in the original | from which point every upgrade can be bought: the original goes by the money your missions have brought in; or after 8, 6, 4 or 2 missions, or from the start. They still cost money |
| Vests work under disguises | on | a bought vest protects in all clothes. In the original only the most expensive one does, the others count only while you wear your suit |

#### Wacky upgrades

On a page of their own under *Cheats*. They are free, all off at first and never written into your profile. With *Own loadout for each player* they stand in purple in the equipment list, and everybody can leave them at home; otherwise everybody has them.

| Option | What it does |
|---|---|
| All of them | all of the following at once |
| Surprise me | at every start each player gets one of them by chance; the ticked ones, or all |
| ***Rounds*** | |
| Explosive rounds | they explode where they hit, people, walls and things. Mind the distance |
| Cannon rounds | whoever is hit is flung through the air as a rag doll, at the moment of the hit |
| Zombie rounds | whoever is hit becomes a zombie. The shot itself does no harm |
| Swap rounds | you and whoever you hit swap places. The shot hurts like any other |
| Sleepy rounds | whoever is hit falls asleep at once. The shot does no harm and makes no sound |
| Magnet rounds | whoever is hit flies to you as a rag doll. The shot hurts like any other |
| Ricochet rounds | every shot that hits goes on to the nearest person, up to 10 metres |
| Vampire rounds | every hit gives you 10 health |
| ***Guns*** | |
| Lucky bullets | every hit does something else: flying, sleep, health, coins, a bigger head, or you swap places |
| Party rounds | whoever is hit goes up in the air as a rag doll, in a shower of coins. The shot hurts like any other; whoever survives gets up again |
| Golden gun | one hit is enough, wherever it lands |
| Endless magazine | the magazine never gets empty, and an automatic weapon fires for as long as the trigger is held |
| Hair trigger | every gun you hold fires three times as fast |
| Decoy rounds | where a bullet goes into a wall, people come to look. The shot itself makes no sound |
| Gun roulette | every kill with a gun brings you another small gun |
| Drill rounds | bullets go through walls, doors and people |
| Teleport rounds | you go where your bullet lands, at the foot of a wall if it hits one. Neither shot nor impact can be heard |
| Rampage rounds | whoever you hit gets a gun, moves from cover to cover and shoots at everybody near, you too, until they are killed; with nobody in sight for 10 seconds they pass out |
| ***Mines*** | |
| Black hole mine | with a mine in hand, Reload chooses it. After 3 seconds it pulls in everybody within 25 metres except the one who placed it, after 7 it explodes |
| Bouncy mine | with a mine in hand, Reload chooses it. It hops about for 6 seconds, then explodes |
| Freeze mine | with a mine in hand, Reload chooses it. Whoever comes near and everybody around stands still for 10 seconds |
| Party mine | with a mine in hand, Reload chooses it. Everybody around goes up in the air. It does not explode |
| Chain mines | when one of your mines goes off, all your others follow |
| Rubber duck | with a mine in hand, Reload chooses it. People come to look at it, then it explodes |
| ***Coins and tools*** | |
| Coin rain | one throw, twenty coins |
| Swap coin | throw a coin and the moment it touches the ground you are there (if somebody can stand there) |
| Exploding coin | throw a coin and it explodes where it lands |
| Skeleton key | every lock opens at once, and it counts as any keycard or VIP pass somebody wants to see |
| Zombie syringe | whoever gets a syringe becomes a zombie |
| Giant coin | a thrown coin gets huge and knocks out everybody where it lands |
| Truth syringe | whoever gets a syringe tells you everything: every lock opens for you for 2 minutes |
| Quick change | changing clothes takes a quarter of the time |
| ***On the player*** | |
| Big push | whoever is shoved flies through the air. It does not hurt |
| Second life | once per mission you go on with full health instead of dying |
| Rubber vest | shots do a fifth of the harm and push the shooter away |
| Ghost suit | once per mission, when your health falls below 40 %, nobody sees you for 10 seconds |
| Energy drink | painkillers and adrenaline make you two and a half times as fast for 20 seconds |
| Moon boots | no fall hurts you, however deep |
| Bottomless pockets | large weapons can be put away like a pistol |
| Hide anything | no search and no metal detector finds what is in your pockets |
| ***Whole game*** | |
| Big heads | everybody has one, in every view |
| Shared pain | everybody within 5 metres feels the shot too |
| Tiny 47s | all players are half as tall |
| Slow head shots | a hit in the head slows the game down for a moment, for everybody |
| Low gravity | dead bodies and thrown things float down slowly |
| X-ray scope | through a scope you see everybody's bones, behind walls too; armed people are orange |
| Everybody armed | civilians who would run from you fight instead: they take cover, follow you, close in and reload like the mission's guards, up to three at a time against each player, with worse aim than guards, each with any gun the mission has. When they have lost you they put the gun away and go back to what they did |

### Bug fixes

Faults of the original game.

| Option | At first | What it does |
|---|---|---|
| No falling through floors | on | a climb through a window that is broken off could leave 47 without collision for the rest of the mission |
| Best lock pick works | on | the best lock pick did nothing for whoever had bought the cheaper one before |
| Bars keep their music | on | The Murder of Crows: the three bars had no music of their own while a piece of the mission played, and the rock bar allowed no alarm music. The piece comes back when you leave, from its beginning |
| Bribes need enough money | on | bribes and a new identity worked in full with an empty account |
| Keep the best mission result | on | a worse replay could replace the better result of a mission. The higher earnings count, with the lower notoriety of the two |
| Game timing | Like 60 fps | the original counts some things in pictures instead of time: disguises, picking locks, guards calming down, aim at a moving target, throwing, falling objects, the life 47 loses on the table in Requiem (always as at 30, unless "Original"). The game got easier or harder with the speed of the PC. Now it plays as at 60 pictures per second, or as at 30, on every PC |

### Cheats

All off at first.

![The page with the cheats](docs/pictures/cheats.jpg)

| Option | What it does |
|---|---|
| Unlimited money | you can buy anything, nothing is taken off |
| All weapons | every weapon that can be collected is there to choose |
| All upgrades for sale | upgrades need no earlier missions, but still cost money |
| Unlimited ammunition | magazines and spare bullets do not go down |
| Cannot be hurt | for everyone or for one player. Not in contracts |
| No notoriety | missions add none |
| All missions | every mission can be chosen |
| Zombies | the Easter egg of Death on the Mississippi in any mission: everyone drops what they hold and staggers after the nearest player. They get up again unless shot in the head. What the mission had planned for them no longer happens. To end it, switch it off and restart |

Money and weapons from cheats are left out whenever the game saves your profile. Switch them off and you have what you had before, plus what you earned; upgrades you bought stay. A mission played with a cheat (All missions aside) counts for the player statistics, but does not replace an earlier result. The profile from before your first cheat is kept as `Profile.beforecheats`.

## What the team shares

- **Keycards** count for everybody, in every mission: one player with the card is enough. Real keys, passes and invitations only work for whoever carries them.
- **Clothes that lie ready** in a mission can be taken once by each player; clothes from a body are for one player.
- **Requiem:** everybody lies there at the beginning, player 1 on the table and the others beside it, and all get up together.

![Requiem: four players in white suits get up together from the floor of the church](docs/pictures/requiem.jpg)

- **Weapons in the crate** of a mission are there once for the whole team.
- **Saving during a mission** keeps place, health, clothes, weapons and items of everybody.
- **The pages after a mission** are new, playing alone as well. "Mission accomplished": a column for each player and one for the team, with kills by kind, shots and accuracy, preferred weapon, disguises, bodies hidden and found, witnesses, and each player's part of the rating lost. "Mission performance": noise, violence and rating of everybody. "Mission breakdown": the money. There is one rating for the team, as before, and "Upload scores" is gone (Enhancements > Menus and display, "New results pages": off brings the original pages back).

![Mission accomplished with four players: kills, shots, stealth and rating lost for each of them](docs/pictures/results.jpg)

![Mission performance: noise, violence and rating of each player and of the team](docs/pictures/performance.jpg)

## Contracts

![Two players side by side get a new target and the method](docs/pictures/contracts-two-players.jpg)

For 2 to 4 players, in any mission except the training, the funeral and the hideout. Somebody on the map is the target and carries a red diamond. The way it should die is shown on the screen, and everybody gets the tool for it. That way gives 2 points, any other way 1 (you can change both).

1. **The hunt.** Friendly fire is off. Whoever goes down is back at the start after five seconds.
2. **The escape.** Whoever made the kill is marked, friendly fire is on, and has to reach the exit to get the points, with 1 more for the rank Silent Assassin or Professional. A player who stops the marked one gets 1 point instead; if a guard does, nobody scores.
3. The map restarts with a new target, until somebody has enough points (option "Keep the map": it does not restart between targets). It also restarts if all are down at once.

**First to kill:** the kill itself gives the points, nobody has to escape. **Elusive target:** no diamond, no distance and nothing on the map, only a name and the method.
Nothing is written into your profile.

| Method | How |
|---|---|
| Fiber wire | sneak up from behind with the wire in hand, hold the right trigger and let go when you are close |
| Poison syringe | from behind, close, look at the target, right trigger |
| Bomb | take the mine in hand and put it down with Y. Then the detonator, within about 25 m of the bomb: hold the right trigger. It takes a few seconds |
| Something thrown | hold the left stick down with the knife or tool in hand |

All rules in detail: [docs/CONTRACTS.md](docs/CONTRACTS.md).

## Loadout

![Four players choosing weapons and upgrades](docs/pictures/loadout.jpg)

With Options > Split screen > Team rules > "Own loadout for each player" the page for weapons has a column for each player, and everybody chooses at the same time with their own controller. It takes effect with the next mission's briefing.

- Each player takes up to one pistol, one submachine gun and one large weapon, as in the original. Large weapons that cannot be hidden wait in the ICA crate.
- The upgrades open in the player's own column, with what they do under the list. Money and everything bought are shared: an upgrade is paid for once, and then each player decides whether to fit it.
- Below the game's upgrades are twenty-one more. Eight change numbers, in three steps each:

  | Upgrade | Step 1 | Step 2 | Step 3 |
  |---|---|---|---|
  | Recoil spring: less recoil | 20 % | 40 % | 60 % |
  | Match barrel: more precise | 40 % | 70 % | 90 % |
  | Stronger rounds: more damage | 10 % | 20 % | 35 % |
  | Heavy rounds: more impact | 25 % | 50 % | 100 % |
  | Long barrel: bullets fly further and keep their full damage for longer | 2 times | 3 times | 5 times |
  | Bigger magazine: more rounds | 25 % | 50 % | 100 % |
  | Faster trigger: faster fire | 10 % | 20 % | 35 % |
  | Quick hands: faster reload | 50 % | 100 % | 200 % |

  Fourteen more change what the weapon does:

  | Upgrade | Step 1 | Step 2 | Step 3 | For |
  |---|---|---|---|---|
  | Piercing rounds: go through more people or doors | 1 | 2 | 4 | all |
  | Hollow points: hits on arms and legs count this much of a body hit | 60 % | 80 % | 100 % | all |
  | Tight choke: tighter spread | 20 % | 40 % | 60 % | shotguns |
  | Subsonic rounds: shots are heard less far | 20 % | 35 % | 50 % | all |
  | Marking rounds: a mark over whoever was hit, for all players | 30 s | 60 s | 120 s | all |
  | Tranquilliser rounds: people fall asleep at once, nobody dies, the shot makes no sound | yes | | | all |
  | Folding stock: fits under the suit like a pistol | yes | | | rifles, shotguns; not sniper rifles |
  | Silencer: how far away shots are heard, 20 m without one | 7 m | 3 m | nobody hears them | all |
  | Scope: four zoom levels on any weapon; a weapon that has a scope keeps its tube. Each step has marks of its own, the third shows the distance to what you aim at | yes | zooms in 50 % further | 100 % further | all |
  | Night-vision scope: the darker it is, the brighter the picture in the scope. With its own marks and a rubber eyepiece | yes | | | all; needs a scope |
  | Spare magazines: more magazines at the start, on top of the game's own extra ammo | 3 | | | 47's own weapons |
  | Bipod: the scope sways less | 40 % | | | all except pistols; needs a scope |
  | One-handed grip: a large weapon is carried and fired with one hand, the other stays free. Reloading and looking through a scope still take both. It is seen from as far away as before | yes | | | all that need two hands |
  | Knockback rounds: whoever is hit is thrown back as a rag doll and gets up again if they survive. Not together with tranquilliser rounds | 2 m | 4 m | 6 m | all except submachine guns |

  Weapons you brought home from missions, the TMP for example, can have these too, except the spare magazines. Guards who carry the same weapon are not affected.

  ![Four players, four scopes: Scope 1, 2 and 3 and the night-vision scope](docs/pictures/scopes.jpg)

  They come on top of the game's own, have no drawbacks, and become available and cost as much as the game's upgrades of the second to fourth level. In splitscreen the three small squares show the steps: yellow is fitted, white is bought. Signs in the list are yellow when fitted, grey when not, red when the upgrade comes with later missions. What was bought is kept in `upgrades.txt` in the game's folder and stays there when the mod is taken out.
  ![The upgrades of a weapon, with what the chosen one does](docs/pictures/upgrades.jpg)

- **Playing alone, or with one loadout for all,** you keep the game's own pages, sharper and wider. With several players, everybody gets what is ticked and fitted there. "Weapons select" has larger rows, a tick at what comes along, and signs and names of what is fitted. The new upgrades stand in the same row as the game's own, and "Discard" takes them back like the rest. Where one of the game's models fits (scopes, silencers, magazines, ammunition boxes), it turns next to the description as usual. Weapons brought home from missions can be upgraded too: stand on one in the list and choose "Upgrade"; up to three have a row below the agency's five. Options > Enhancements > Gameplay > "More upgrades" (on) turns ours off.

  ![Playing alone: one of the new upgrades for the Silverballer](docs/pictures/upgrades-alone.jpg)

- Equipment such as vests, lock picks, painkillers and the extra mine is bought once too. Everybody has it, and can leave it at home. There are seventeen new pieces, also without drawbacks:

  | Equipment | What it does |
  |---|---|
  | Electric lock pick | locks take a quarter of the time |
  | Quiet lock pick | nobody notices for the first 3 seconds |
  | Plate vest | half the damage |
  | Padded vest | a quarter of the damage from explosions and falls |
  | Strong painkillers | give back full health |
  | Second pack | two painkillers and two adrenaline |
  | Long adrenaline | nothing hurts for 8 seconds as well |
  | Stimulant | painkillers and adrenaline make you a third faster for 60 seconds |
  | First-aid kit | partners are revived twice as fast |
  | Second syringes | one more sedative and one more poison syringe |
  | Longer fiber wire | reaches people a step further away, from behind |
  | Soft soles | walking is not heard; running still is |
  | Heavier coin | heard from twice as far |
  | Throwing arm | what you throw flies up to twice as far, knives half as far again. It goes where you look, so look up a little |
  | Hidden holster | metal detectors and searches miss pistols and submachine guns that are put away |
  | Trip wire mine | placed on a wall it stretches a wire straight away from it, up to 5 m; whoever crosses it sets it off, players too |
  | Timed mine | goes off after 10, 30 or 60 seconds |
  | Proximity mine | wakes up after 3 seconds and goes off when somebody comes within 1.5 m, but not for players |

  With a remote mine in your hand, the reload button chooses which kind it will be; the name is shown at the bottom of your view.
  Timed and proximity mines also work when dropped, put into a box or slipped into a pocket. Picking one up again stops it, and the
  detonator works on all of them.

- A weapon keeps the upgrades of whoever brought it, also when somebody else picks it up.
- The choices are remembered. A player without a controller takes the same as last time; player 1 can step into that column.
- The mission begins when everybody is ready, or when player 1 holds Start.

| | Controller | Player 1's keyboard and mouse |
|---|---|---|
| Choose a field, a weapon | stick or D-pad | arrow keys, click |
| Upgrades, fit, buy (twice) | A | Enter, click |
| Step of a new upgrade down, up | stick or D-pad left, right | left and right arrow keys |
| Back | B | Esc |
| Ready | Start or Y | Space |
| Begin at once | player 1 holds Start | hold Space, or click "Start mission" |
| Column of a player without a controller | player 1: LB or RB | Tab, click |

## Your own music

The mod can play music files of yours in the missions and in the menus, shuffled, beside the game's own music or instead of it. No music comes with it.

1. The installer makes a folder `music` in the game's folder, with four folders in it. With the game closed, put your files in: FLAC, MP3, M4A, AAC, WMA or WAV. New files are found at the next start.
2. In the game, set Options > Enhancements > Music > "Music" to Mixed or Mine only.

| Folder | Plays |
|---|---|
| `calm` | in the mission, as long as nobody is after you |
| `alarm` | when they are. Afterwards the calm track goes on where it stopped |
| `event` | for short pieces at special moments |
| `menu` | in the main menu, the briefing, the loadout and on the results. With "Mixed" chance decides there too between the game's sound and yours. The voice of the briefing stays, and yours is quiet while it speaks |

- An empty folder means: the game's music there, also with "Mine only".
- Every track plays once before one comes again. "Mixed" never picks the same side more than twice in a row.
- The mod makes all tracks as loud as the game's own: each plays at the volume of the piece it stands for. The game's "Music" slider moves both, "Volume of my music" only yours.
- Music that belongs to a place stays the game's: the opera, radios, bars and clubs.
- A file named after one of the game's pieces, put straight into `music`, replaces only that piece: `Apocalypse.mp3`, for example. The names stand at the top of [src/mine.h](src/mine.h).
- Only parts of a file: write a text file `music\parts.txt` with a line for each part, `file | from | to | folder`. Without an end it plays to the end of the file.

```
Hotel Themes.flac | 0:00 | 5:44 | calm
Hotel Themes.flac | 5:44.4 | | alarm
```

## Problems

| What | What to do |
|---|---|
| All controllers move player 1 | switch Steam Input off for this game (Install, step 3) |
| Another mod already uses `dinput8.dll` | nothing to do: the installer then puts this one in as `dsound.dll` or `winmm.dll`, and both can stay. If you add such a mod later, let it replace the file and run the installer again. A `d3d9.dll` of another mod is left alone too |
| The game does not start after installing | update the graphics driver, or delete `d3d9.dll` from the game's folder: the mod works without it, only slower |
| Text is too small | Options > Enhancements > Menus and display > Menu size and In-game display size |
| Somebody is stuck or fell off the map | both sticks pressed in for a second, or F9 |
| The game crashes, or something is wrong | see below |

**Reporting a problem:** double-click `Report a problem.bat` from the package. It asks what happened and puts the logs, the crash reports and the mod's settings into one zip on your desktop. Nothing is sent by itself.
Then send the zip to whoever gave you the mod, or [report it here](https://github.com/abrankin736/hitman-blood-money-splitscreen-plus/issues/new?template=bug_report.yml) (needs a free GitHub account, and everybody can read it). The zip holds the names of the players and what kind of PC you have; a crash report can also hold your Windows name.

Known faults and what has been fixed: [docs/REPORTS.md](docs/REPORTS.md). The version stands bottom right on the mod's option pages.

## For developers

The mod is a stand-in `dinput8.dll` (or `dsound.dll`, `winmm.dll`; the same file, only the name decides) that changes the running game in memory. Steam's ownership check stays as it is.

| File | What is in it |
|---|---|
| [HANDOVER.md](HANDOVER.md) | start here: rules, how the mod works, what is open |
| [docs/BUILDING.md](docs/BUILDING.md) | building, testing, making a package, all tools |
| [docs/NOTES.md](docs/NOTES.md) | history: findings with addresses, test runs, dead ends |
| [docs/DECISIONS.md](docs/DECISIONS.md) | what was decided and why, ideas for later |
| `src/split.cpp` | list of all source files, one line about each |

**Not in this repository:** game files, unpacked or decompiled game code, saves and play logs.

## Credits

The full list, also of what was only looked at: [docs/CREDITS.md](docs/CREDITS.md). In short:

- [Open Blood Money](https://github.com/RobiasTheTieper/open-blood-money) (MIT), a decompilation of the PS2 version, is the guide for everything here. Addresses for the PC version were checked separately.
- [SDL 3](https://github.com/libsdl-org/SDL) (zlib licence) for controllers and [DXVK](https://github.com/doitsujin/dxvk) (zlib licence) for speed. Both are in the package, not in this repository.
- The makers of the mod [Requiem](https://github.com/Stenda-Group/Requiem) found that 47 can fall through floors after a broken off climb.
- All pictures but one are our own drawings after the game's originals by IO Interactive (`art/`). The one of 47 behind the profiles is their artwork, © IO Interactive / Eidos, from the game's press disc kept by the [Internet Archive](https://archive.org/details/HitmanBloodMoneyGermanyEnDeProduktinformation). The logo in the main menu was drawn with the help of a large copy from the [LaunchBox Games Database](https://gamesdb.launchbox-app.com/games/details/5099-hitman-blood-money) and line art of the emblem from [Worldvectorlogo](https://worldvectorlogo.com/logo/hitman-1).
- The names of the themes belong to the owners of those games, films and series. The mod only uses colours and has nothing to do with them.
