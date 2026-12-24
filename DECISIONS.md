# Decisions made while the owner was away

Started 24 December 2026, 02:20. Each one took the option that looked best at the time and can still be changed. "Undo" says how.

| # | About | Question | Chosen | Why | Undo |
|---|---|---|---|---|---|
| 1 | Suit colours | The game's own sliders hold eight words only; how to offer 24 colours? | A small panel with all colours as squares, opened from the row of that player | Everything is seen at once, one press to choose | Eight colours on a slider |
| 2 | Everyone is down | How long until "Mission failed" when all players are down at once? | The game's own ten seconds, not the mod's twenty | It is the original's rule, and nobody is left to help anyone up | One line in `dying.h` |
| 3 | Revived players | A player who is helped up loses the count of head shots he has taken (the game kills at a certain number) | Keep it that way | Otherwise he falls again at the first shot | One line in `dying.h` |
| 4 | Weapons at the end | The game takes home the weapons player 1 carries. What about the others? | Everybody alive at the end brings his weapons home; a dead player's stay behind | Same rule as the original, for each player | `home=0` |
| 5 | Syringes | Two of each kind for the team, or for each player? | For each player | "Four different 47s", each with what one 47 has | `syringes=0` |
| 6 | Own suit and own guns | The rating takes points off if a suit or a custom weapon is left behind on Professional. Who is judged? | Still only player 1, as before | A rule for the whole team changes the rating a lot; better decided together | - |
| 7 | Mardi Gras crowd | The game has room for the crowd of two views | Four times the room (about 4000 people drawn, all views together) | Players 3 and 4 saw empty streets | `flowstore=0` |
| 8 | Black ties | The untouched game also turns a tie black in the shade, with one player | Corrected for everybody, so it differs from the original here | You reported it as a fault, and no rule of the game depends on it | `tielight=0` |
| 9 | Bodies found | Whose rank suffers when a body is found? | Whoever hurt that person last | The team rating stays exactly as the game counts it; this is only for each player's own rank | - |
| 10 | Explosions | Whose kill is it when a gas can or a bomb goes off? | The owner of the bomb; for a gas can whoever fired in the three seconds before | The game names only the can itself | - |
| 11 | Controller sticks | The dead area in the middle was worked out per direction | For both directions together, as the original does; size left at Microsoft's 24 % (the console version has 30 %) | Slanting pushes are no longer bent towards straight on | One number in `pads.h` |

# Ideas for later, to choose from

Nothing here is built. The first four are the ones I would pick.

| | Idea | What the players get | Effort |
|---|---|---|---|
| 1 | "Restart" shows who and why | On "Mission failed": who died, where and by whom, before the restart | small |
| 2 | Look speed, invert and vibration per player | These three are one setting for all today | small |
| 3 | Loadouts kept per player | Everybody's last choice of weapons is offered again in the next mission | medium |
| 4 | Contracts alone | The contracts mode for one player, against the clock (you liked it earlier) | medium |
| 5 | Contracts: weekly list | The same row of targets and methods for everyone who types the same word, to compare scores | medium |
| 6 | Team rating with a share | The results page says how much of the rating each player cost or saved | small |
| 7 | Own suit in every mission | The chosen colour also on the special suits (M00, M12, M13) where 47 starts in other clothes | medium |
| 8 | Speed | Preparing the picture once for all four views instead of four times; the biggest gain left, and the hardest | large |
| 9 | Save partner's place | Players 2-4 come back where they were after loading a save (benched by you so far) | medium |
