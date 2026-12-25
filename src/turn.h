// Whose turn it is.

// ---- input per player ----
// 47's movement code works on "the current 47" (game data +0xA40), so every player is made current while his own update runs, and
// stick reads made during it are his.
// a player's own update is running. g_base: whose turn it is otherwise - player 1's, or whoever has the inventory open (it pauses
// the game and fills the screen)
static bool g_inTurn;
static int g_player = 1, g_base = 1;
static bool g_invOpen;
int g_bot;
static volatile LONG g_lastUpd;
