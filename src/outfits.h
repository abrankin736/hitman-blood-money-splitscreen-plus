// Where the parts are in the pictures of all clothes (issues 82 and 112), read off the pictures themselves: which of them belongs
// to
// which part, in hundredths of the picture (left, top, right, bottom). A later box goes over an earlier one.
// Part: J jacket or whatever is worn on top, S shirt, T tie, G gloves, L trousers, B belt and braces, F shoes, H hat, O glasses,
// M metal (watch, chain, buckle, badge), N skin, K stays as it is. A small letter: the same part, but another cloth with its own
// average. How: 0 all but skin, 'n' skin tones too, 'd' only what is dark, 'v' only what is very dark, 'g' all but what is very
// light, 'l' only what is light,
// 'm' all but what is light, 'b' all but
// blood, 'e' an oval with full corners (lenses), 'w' only what is white, 'p' print on dark blue: what is light or green,
// 'r' only what is strongly red, 'y' only what is grey or blue
struct OutBox {
    char part;
    u8 left, top, right, bottom;
    char how;
};

// clang-format off
static const OutBox OUT_AFRIKANER[] = { { 'N', 0, 0, 50, 46, 0 }, { 'S', 0, 50, 50, 100, 0 }, { 'J', 50, 0, 100, 100, 0 }, { 'K', 82, 54, 100, 100, 0 } };
static const OutBox OUT_ALLJ[] = { { 'J', 0, 0, 100, 100, 'n' } };
static const OutBox OUT_ARM[] = { { 'N', 0, 0, 100, 100, 0 }, { 'S', 0, 0, 40, 100, 'w' } };
static const OutBox OUT_BIKINI[] = { { 'N', 0, 0, 100, 100, 0 }, { 'S', 0, 0, 100, 100, 'w' } };
static const OutBox OUT_BARE[] = { { 'N', 0, 0, 100, 100, 0 } };
static const OutBox OUT_BOATBOSS[] = { { 'N', 0, 0, 50, 46, 0 }, { 'S', 0, 43, 50, 100, 0 }, { 'H', 23, 43, 50, 91, 0 }, { 'J', 50, 0, 100, 100, 0 } };
static const OutBox OUT_BOATLEGS[] = { { 'F', 78, 0, 100, 100, 0 }, { 'L', 0, 0, 78, 100, 0 }, { 'K', 0, 0, 78, 31, 0 }, { 'S', 28, 0, 50, 31, 0 } };
static const OutBox OUT_BRACES[] = { { 'N', 0, 0, 50, 100, 0 }, { 'J', 0, 0, 33, 62, 0 }, { 'J', 33, 0, 50, 37, 0 }, { 'J', 0, 60, 8, 100, 0 }, { 'J', 50, 0, 100, 100, 0 }, { 'B', 50, 0, 100, 100, 'v' }, { 'M', 46, 32, 51, 42, 0 }, { 'T', 72, 51, 79, 59, 0 } };
static const OutBox OUT_CAP2[] = { { 'H', 0, 0, 100, 50, 0 }, { 'h', 0, 50, 100, 100, 0 } };
static const OutBox OUT_CAP52[] = { { 'H', 0, 0, 100, 54, 0 } };
static const OutBox OUT_CAPM00[] = { { 'H', 0, 0, 100, 54, 'm' }, { 'M', 0, 88, 100, 100, 0 } };
static const OutBox OUT_CAPGLASS[] = { { 'H', 0, 0, 100, 53, 'd' }, { 'h', 0, 0, 100, 53, 'l' }, { 'h', 0, 30, 100, 53, 0 }, { 'O', 0, 58, 100, 100, 0 }, { 'K', 9, 64, 47, 88, 'e' }, { 'K', 74, 72, 97, 98, 'e' } };
static const OutBox OUT_CAPGLASSM01[] = { { 'H', 0, 0, 100, 56, 'm' }, { 'K', 41, 18, 61, 31, 'p' }, { 'O', 0, 58, 100, 100, 0 }, { 'K', 9, 64, 47, 88, 'e' }, { 'K', 74, 72, 97, 98, 'e' } };
static const OutBox OUT_CAPGLASSM08[] = { { 'H', 0, 0, 100, 53, 'd' }, { 'h', 0, 0, 100, 53, 'l' }, { 'O', 60, 58, 100, 100, 0 }, { 'K', 74, 72, 97, 98, 'e' } };
static const OutBox OUT_CLOWN[] = { { 'J', 0, 0, 100, 100, 'n' }, { 'S', 33, 0, 50, 17, 0 }, { 'N', 7, 60, 28, 100, 0 }, { 'G', 25, 38, 50, 98, 'l' }, { 'H', 46, 35, 51, 45, 0 } };
static const OutBox OUT_CLOWNLEGS[] = { { 'F', 78, 0, 100, 100, 0 }, { 'L', 0, 0, 78, 80, 0 } };
static const OutBox OUT_CREW[] = { { 'N', 0, 0, 50, 100, 0 }, { 'J', 0, 0, 33, 58, 0 }, { 'J', 33, 0, 50, 37, 0 }, { 'J', 0, 60, 8, 100, 0 }, { 'G', 27, 46, 50, 100, 'n' }, { 'J', 50, 0, 100, 100, 0 }, { 'B', 60, 0, 91, 37, 'v' }, { 'B', 58, 37, 69, 100, 'v' }, { 'B', 81, 37, 92, 100, 'v' }, { 'M', 45, 33, 52, 44, 0 } };
static const OutBox OUT_DRUGLAB[] = { { 'N', 0, 0, 24, 72, 0 }, { 'J', 0, 0, 22, 26, 'l' }, { 'J', 24, 0, 55, 100, 'l' }, { 'J', 0, 70, 55, 100, 0 }, { 'J', 55, 0, 100, 100, 0 }, { 'L', 55, 0, 100, 100, 'd' } };
static const OutBox OUT_ELITEWED[] = { { 'N', 0, 0, 50, 45, 0 }, { 'S', 0, 45, 50, 100, 0 }, { 'T', 17, 45, 25, 100, 0 }, { 'H', 25, 45, 50, 76, 0 }, { 'J', 50, 0, 100, 100, 0 } };
static const OutBox OUT_EMBASSY[] = { { 'N', 0, 0, 50, 46, 0 }, { 'S', 0, 44, 50, 100, 0 }, { 'T', 30, 44, 50, 85, 0 }, { 'J', 50, 0, 100, 100, 0 } };
static const OutBox OUT_GANG01[] = { { 'N', 0, 0, 50, 100, 0 }, { 'S', 0, 0, 20, 100, 'l' }, { 'M', 18, 0, 38, 30, 0 }, { 'h', 19, 75, 37, 100, 0 }, { 'J', 50, 0, 100, 100, 'm' } };
static const OutBox OUT_GANG02[] = { { 'J', 0, 0, 50, 57, 'm' }, { 'S', 0, 57, 33, 100, 0 }, { 'j', 50, 0, 100, 100, 'm' }, { 'j', 33, 55, 100, 100, 'm' } };
static const OutBox OUT_GLASS[] = { { 'O', 0, 58, 62, 100, 0 }, { 'K', 9, 64, 47, 88, 'e' } };
static const OutBox OUT_GLASSM06[] = { { 'O', 0, 0, 50, 24, 0 }, { 'H', 0, 42, 50, 100, 0 }, { 'K', 7, 3, 43, 18, 'e' }, { 'J', 50, 0, 100, 100, 'n' } };
static const OutBox OUT_GLASSM10[] = { { 'O', 0, 0, 68, 40, 'n' }, { 'O', 0, 58, 62, 100, 0 }, { 'K', 9, 64, 47, 88, 'e' } };
static const OutBox OUT_GLASSM12[] = { { 'O', 0, 0, 56, 50, 0 }, { 'O', 0, 58, 62, 100, 0 }, { 'K', 9, 64, 47, 88, 'e' } };
static const OutBox OUT_GUARD[] = { { 'N', 0, 0, 50, 50, 0 }, { 'S', 0, 47, 50, 100, 0 }, { 'T', 17, 47, 25, 100, 0 }, { 'J', 50, 0, 100, 100, 'n' } };
static const OutBox OUT_GUEST[] = { { 'N', 0, 0, 50, 46, 0 }, { 'S', 0, 44, 50, 100, 0 }, { 'T', 22, 44, 36, 58, 0 }, { 'T', 35, 44, 49, 90, 0 }, { 'T', 21, 72, 35, 89, 0 }, { 'J', 50, 0, 100, 100, 0 } };
static const OutBox OUT_GUESTM02[] = { { 'N', 0, 0, 50, 46, 0 }, { 'S', 0, 44, 50, 100, 0 }, { 'T', 22, 44, 36, 58, 0 }, { 'T', 35, 44, 49, 90, 0 }, { 'T', 21, 72, 35, 89, 0 }, { 'J', 50, 0, 100, 100, 0 }, { 'K', 76, 55, 82, 82, 0 } };
static const OutBox OUT_HAT[] = { { 'H', 0, 0, 100, 100, 0 } };
static const OutBox OUT_HATS2[] = { { 'H', 0, 0, 100, 51, 'n' }, { 'h', 0, 51, 100, 100, 'n' } };
static const OutBox OUT_JEANS[] = { { 'F', 78, 0, 100, 100, 0 }, { 'L', 0, 0, 78, 100, 0 } };
static const OutBox OUT_JOGGER[] = { { 'F', 78, 0, 100, 100, 0 }, { 'L', 0, 0, 78, 100, 0 } };
static const OutBox OUT_JOURNALIST[] = { { 'N', 0, 0, 50, 46, 0 }, { 'S', 0, 44, 50, 100, 0 }, { 'T', 24, 44, 37, 57, 0 }, { 'T', 37, 44, 50, 90, 0 }, { 'J', 50, 0, 100, 100, 'n' } };
static const OutBox OUT_LAWYER[] = { { 'N', 0, 0, 50, 46, 0 }, { 'S', 0, 44, 50, 100, 'b' }, { 'T', 30, 44, 50, 90, 'd' }, { 'J', 50, 0, 100, 100, 0 } };
static const OutBox OUT_LEGS[] = { { 'F', 78, 0, 100, 100, 0 }, { 'L', 0, 0, 78, 100, 0 }, { 'B', 0, 2, 78, 10, 0 }, { 'M', 33, 1, 42, 11, 'l' } };
static const OutBox OUT_MARINE[] = { { 'G', 0, 0, 50, 43, 0 }, { 'H', 0, 43, 31, 100, 0 }, { 'K', 31, 50, 30, 85, 0 }, { 'K', 16, 50, 30, 85, 0 }, { 'J', 30, 43, 50, 100, 0 }, { 'J', 50, 0, 100, 100, 0 }, { 'B', 50, 46, 100, 56, 'l' }, { 'K', 50, 80, 72, 100, 0 } };
static const OutBox OUT_MASK[] = { { 'H', 0, 0, 100, 53, 0 }, { 'J', 50, 53, 100, 100, 0 } };
static const OutBox OUT_MOVIESTAR[] = { { 'N', 0, 0, 50, 46, 0 }, { 'S', 0, 44, 50, 100, 0 }, { 'J', 24, 44, 50, 89, 0 }, { 'J', 50, 0, 100, 100, 0 } };
static const OutBox OUT_MUSEUM[] = { { 'N', 0, 0, 50, 46, 0 }, { 'S', 0, 46, 50, 100, 0 }, { 'T', 17, 46, 25, 100, 0 }, { 'K', 26, 46, 46, 72, 0 }, { 'J', 50, 0, 100, 100, 'n' } };
static const OutBox OUT_OFFICE[] = { { 'N', 0, 0, 50, 46, 0 }, { 'S', 0, 44, 50, 100, 0 }, { 'T', 24, 44, 37, 57, 0 }, { 'T', 37, 44, 50, 90, 0 }, { 'K', 0, 44, 24, 76, 0 }, { 'J', 50, 0, 100, 100, 0 } };
static const OutBox OUT_OPERAACC[] = { { 'H', 0, 0, 100, 60, 0 }, { 'M', 24, 16, 76, 49, 'l' } };
static const OutBox OUT_OVERALL[] = { { 'L', 0, 0, 51, 59, 0 }, { 'J', 51, 0, 100, 82, 0 }, { 'S', 71, 39, 80, 45, 0 }, { 'S', 72, 45, 79, 46, 0 }, { 'S', 72, 46, 78, 47, 0 }, { 'S', 73, 47, 78, 48, 0 }, { 'S', 74, 48, 77, 49, 0 }, { 'S', 74, 49, 76, 50, 0 }, { 'J', 0, 59, 32, 100, 0 }, { 'F', 28, 58, 32, 100, 'm' }, { 'F', 32, 58, 51, 74, 0 }, { 'F', 32, 72, 44, 100, 0 }, { 'F', 42, 81, 100, 100, 0 } };
static const OutBox OUT_OVERALLM03[] = { { 'L', 0, 0, 51, 59, 0 }, { 'J', 51, 0, 100, 82, 0 }, { 'S', 71, 39, 80, 45, 'g' }, { 'S', 72, 45, 79, 46, 'g' }, { 'S', 72, 46, 78, 47, 'g' }, { 'S', 73, 47, 78, 48, 'g' }, { 'S', 74, 48, 77, 49, 'g' }, { 'S', 74, 49, 76, 50, 'g' }, { 'J', 0, 59, 32, 100, 0 }, { 'F', 28, 58, 32, 100, 'm' }, { 'F', 32, 58, 51, 74, 0 }, { 'F', 32, 72, 44, 100, 0 }, { 'F', 42, 81, 100, 100, 0 } };
static const OutBox OUT_PARTYM08[] = { { 'N', 0, 0, 50, 46, 0 }, { 'S', 0, 44, 50, 100, 0 }, { 'B', 0, 77, 23, 91, 'd' }, { 'T', 24, 44, 38, 58, 0 }, { 'T', 37, 44, 50, 90, 0 }, { 't', 23, 72, 37, 90, 0 }, { 'J', 50, 0, 100, 100, 0 } };
static const OutBox OUT_PARTYGUARD[] = { { 'N', 0, 0, 50, 100, 0 }, { 'K', 0, 0, 50, 40, 0 }, { 'M', 0, 40, 26, 51, 0 }, { 'J', 50, 0, 100, 100, 0 }, { 'M', 50, 80, 64, 100, 0 } };
static const OutBox OUT_PATIENT[] = { { 'N', 0, 0, 50, 46, 0 }, { 'S', 0, 44, 22, 100, 0 }, { 'L', 22, 44, 50, 100, 0 }, { 'J', 50, 0, 100, 100, 0 } };
static const OutBox OUT_POLITIC[] = { { 'N', 0, 0, 50, 46, 0 }, { 'S', 0, 46, 50, 100, 0 }, { 'T', 17, 46, 25, 100, 0 }, { 'K', 37, 48, 49, 76, 0 }, { 'J', 50, 0, 100, 100, 0 } };
static const OutBox OUT_PORNBOSS[] = { { 'N', 0, 0, 50, 46, 0 }, { 'S', 0, 44, 50, 100, 0 }, { 'T', 0, 44, 14, 61, 0 }, { 'L', 22, 44, 50, 100, 'd' }, { 'J', 50, 0, 100, 100, 'n' } };
static const OutBox OUT_PRIEST[] = { { 'N', 0, 0, 50, 46, 0 }, { 'H', 0, 44, 30, 91, 0 }, { 'K', 0, 91, 30, 100, 0 }, { 'M', 13, 91, 30, 100, 0 }, { 'J', 30, 44, 50, 100, 0 }, { 'J', 50, 0, 100, 100, 0 }, { 'M', 50, 80, 73, 100, 0 } };
static const OutBox OUT_PRIESTLEGS[] = { { 'L', 0, 0, 100, 100, 0 } };
static const OutBox OUT_SAILOR[] = { { 'H', 0, 0, 100, 100, 0 } };
static const OutBox OUT_SANTA[] = { { 'N', 0, 0, 50, 43, 0 }, { 'J', 0, 43, 50, 100, 0 }, { 'J', 50, 0, 100, 100, 'n' }, { 'K', 50, 0, 59, 8, 0 }, { 'K', 50, 7, 55, 12, 0 }, { 'F', 80, 0, 100, 50, 0 }, { 'F', 76, 1, 81, 8, 'd' }, { 'B', 0, 93, 50, 100, 0 }, { 'S', 50, 46, 100, 61, 'l' }, { 'S', 50, 60, 61, 100, 'l' } };
static const OutBox OUT_SANTACAP[] = { { 'H', 0, 0, 100, 100, 0 }, { 'S', 0, 0, 100, 22, 'l' }, { 'S', 0, 74, 100, 100, 'l' } };
static const OutBox OUT_SCIENTIST[] = { { 'N', 0, 0, 50, 46, 0 }, { 'S', 0, 44, 50, 100, 0 }, { 'J', 50, 0, 100, 100, 'n' } };
static const OutBox OUT_SECURITY[] = { { 'B', 0, 0, 100, 47, 0 }, { 'M', 0, 47, 100, 62, 0 }, { 'H', 0, 60, 33, 90, 0 }, { 'K', 33, 60, 100, 90, 0 }, { 'H', 0, 90, 100, 100, 0 } };
static const OutBox OUT_SHEIK[] = { { 'N', 0, 0, 45, 46, 0 }, { 'F', 0, 45, 50, 70, 0 }, { 'S', 0, 70, 50, 100, 'n' }, { 'S', 45, 0, 67, 100, 'n' }, { 'J', 67, 0, 100, 100, 'n' } };
static const OutBox OUT_SHEIKACC[] = { { 'H', 0, 0, 100, 60, 'n' }, { 'H', 0, 60, 59, 100, 'n' }, { 'O', 60, 60, 100, 100, 0 }, { 'K', 74, 72, 97, 98, 'e' } };
static const OutBox OUT_SECBODY[] = { { 'N', 0, 0, 100, 100, 0 }, { 'J', 0, 12, 100, 42, 'w' } };
static const OutBox OUT_SECDRESS[] = { { 'J', 0, 0, 100, 52, 'n' }, { 'L', 0, 52, 100, 100, 'n' } };
static const OutBox OUT_SHIRT[] = { { 'N', 0, 0, 50, 100, 0 }, { 'J', 0, 0, 33, 60, 0 }, { 'J', 33, 0, 50, 34, 0 }, { 'M', 32, 32, 54, 42, 0 }, { 'M', 19, 51, 26, 64, 0 }, { 'M', 0, 94, 33, 100, 0 }, { 'J', 50, 0, 100, 100, 0 }, { 'M', 50, 32, 54, 42, 'l' } };
static const OutBox OUT_SHIRTM08[] = { { 'N', 0, 0, 50, 100, 0 }, { 'J', 0, 0, 33, 100, 0 }, { 'N', 25, 40, 50, 100, 0 }, { 'J', 24, 0, 50, 40, 0 }, { 'M', 0, 94, 33, 100, 0 }, { 'J', 50, 0, 100, 100, 0 } };
static const OutBox OUT_SHIRTPLAIN[] = { { 'N', 0, 0, 50, 100, 0 }, { 'J', 0, 0, 33, 60, 0 }, { 'J', 33, 0, 50, 40, 0 }, { 'J', 50, 0, 100, 100, 0 } };
static const OutBox OUT_SHORTS[] = { { 'N', 0, 0, 100, 100, 0 }, { 'L', 60, 0, 100, 58, 'n' } };
static const OutBox OUT_SMITHLEGS[] = { { 'L', 0, 0, 78, 100, 0 }, { 'N', 78, 0, 100, 100, 0 } };
static const OutBox OUT_SOLDIER[] = { { 'N', 0, 0, 50, 100, 0 }, { 'K', 25, 0, 50, 40, 0 }, { 'J', 0, 0, 25, 54, 0 }, { 'J', 50, 0, 100, 100, 0 } };
static const OutBox OUT_SOLDIERLEGS[] = { { 'F', 0, 0, 34, 100, 0 }, { 'L', 21, 0, 34, 32, 'l' }, { 'K', 66, 40, 100, 100, 0 }, { 'L', 33, 0, 100, 100, 'l' }, { 'B', 33, 18, 100, 42, 'd' } };
static const OutBox OUT_SUIT[] = { { 'N', 0, 0, 50, 46, 0 }, { 'S', 0, 46, 50, 100, 0 }, { 'J', 50, 0, 100, 100, 0 } };
static const OutBox OUT_SUITBOW[] = { { 'N', 0, 0, 50, 46, 0 }, { 'S', 0, 45, 50, 100, 'n' }, { 'T', 22, 72, 37, 90, 0 }, { 'J', 50, 0, 100, 100, 0 } };
static const OutBox OUT_SKIN[] = { { 'N', 0, 0, 100, 100, 'n' } };
static const OutBox OUT_TANK[] = { { 'N', 0, 0, 50, 100, 'n' }, { 'S', 0, 0, 20, 100, 0 }, { 'S', 0, 0, 40, 100, 'l' }, { 'J', 50, 0, 100, 100, 0 }, { 'K', 50, 79, 75, 100, 0 } };
static const OutBox OUT_THERAPIST[] = { { 'N', 0, 0, 50, 46, 0 }, { 'S', 0, 44, 50, 100, 0 }, { 'T', 23, 72, 38, 90, 0 }, { 'K', 37, 44, 50, 91, 0 }, { 'J', 50, 0, 100, 100, 0 }, { 'j', 81, 55, 100, 100, 'n' } };
static const OutBox OUT_TOURISTF[] = { { 'N', 0, 0, 100, 100, 0 }, { 'H', 42, 0, 71, 49, 0 }, { 'J', 42, 0, 70, 25, 'l' }, { 'K', 33, 0, 43, 31, 0 }, { 'J', 0, 31, 43, 70, 0 }, { 'L', 0, 70, 43, 100, 0 }, { 'J', 0, 70, 43, 76, 'l' }, { 'K', 19, 34, 23, 44, 'n' }, { 'F', 43, 82, 67, 100, 'v' } };
static const OutBox OUT_OPERASINGER[] = { { 'G', 0, 0, 50, 44, 'n' }, { 'H', 0, 44, 30, 100, 'n' }, { 'K', 19, 44, 30, 84, 'n' }, { 'J', 30, 43, 50, 100, 'n' }, { 'J', 50, 0, 100, 100, 'n' }, { 'B', 50, 47, 100, 54, 'n' }, { 'K', 50, 13, 51, 79, 'n' }, { 'M', 51, 13, 54, 47, 'l' }, { 'M', 60, 80, 72, 100, 'n' } };
static const OutBox OUT_TOURISTF3[] = { { 'N', 0, 0, 100, 100, 0 }, { 'H', 40, 0, 72, 56, 'w' }, { 'J', 0, 0, 33, 9, 'w' }, { 'K', 33, 0, 43, 31, 0 }, { 'K', 44, 0, 66, 10, 'n' }, { 'J', 0, 31, 43, 100, 0 }, { 'K', 19, 34, 23, 44, 'n' }, { 'F', 43, 82, 67, 100, 'v' }, { 'J', 93, 34, 100, 56, 'w' } };
static const OutBox OUT_TOURISTACC[] = { { 'H', 0, 43, 42, 73, 0 }, { 'H', 0, 73, 100, 100, 0 } };
static const OutBox OUT_TOURISTM03[] = { { 'H', 0, 43, 42, 73, 0 }, { 'H', 0, 73, 100, 100, 0 }, { 'T', 42, 44, 100, 71, 0 } };
static const OutBox OUT_SINGERLEGS[] = { { 'L', 0, 0, 70, 38, 'n' }, { 'l', 0, 38, 70, 100, 'n' }, { 'F', 70, 0, 100, 100, 'n' } };
static const OutBox OUT_TVCREW[] = { { 'J', 0, 0, 50, 100, 'm' }, { 'K', 20, 19, 31, 38, 'p' }, { 'S', 50, 0, 100, 100, 0 }, { 'K', 50, 79, 75, 100, 0 } };
static const OutBox OUT_UNIFORM[] = { { 'L', 0, 0, 51, 59, 0 }, { 'B', 0, 2, 51, 7, 0 }, { 'J', 28, 58, 100, 100, 0 }, { 'J', 51, 0, 100, 82, 0 }, { 'S', 71, 39, 80, 45, 0 }, { 'S', 72, 45, 79, 46, 0 }, { 'S', 72, 46, 78, 47, 0 }, { 'S', 73, 47, 78, 48, 0 }, { 'S', 74, 48, 77, 49, 0 }, { 'S', 74, 49, 76, 50, 0 }, { 'J', 0, 59, 29, 100, 0 }, { 'F', 29, 58, 51, 74, 'v' }, { 'F', 28, 72, 44, 100, 'v' }, { 'F', 42, 81, 100, 100, 'v' } };
static const OutBox OUT_UNIFORMID[] = { { 'L', 0, 0, 51, 59, 0 }, { 'B', 0, 2, 51, 7, 0 }, { 'J', 28, 58, 100, 100, 0 }, { 'J', 51, 0, 100, 82, 0 }, { 'S', 71, 39, 80, 45, 0 }, { 'S', 72, 45, 79, 46, 0 }, { 'S', 72, 46, 78, 47, 0 }, { 'S', 73, 47, 78, 48, 0 }, { 'S', 74, 48, 77, 49, 0 }, { 'S', 74, 49, 76, 50, 0 }, { 'K', 71, 39, 79, 44, 0 }, { 'J', 0, 59, 29, 100, 0 }, { 'F', 29, 58, 51, 74, 'v' }, { 'F', 28, 72, 44, 100, 'v' }, { 'F', 42, 81, 100, 100, 'v' } };
static const OutBox OUT_VEST[] = { { 'N', 0, 0, 50, 46, 0 }, { 's', 0, 44, 50, 100, 0 }, { 'T', 24, 44, 37, 57, 0 }, { 'T', 37, 44, 50, 90, 0 }, { 'T', 23, 71, 37, 90, 0 }, { 'S', 50, 0, 100, 100, 0 }, { 'K', 50, 0, 65, 15, 0 }, { 'J', 65, 0, 100, 100, 'd' } };
static const OutBox OUT_VESTM05[] = { { 'N', 0, 0, 50, 46, 0 }, { 's', 0, 44, 50, 100, 0 }, { 'K', 24, 44, 37, 57, 0 }, { 'K', 37, 44, 50, 90, 0 }, { 'T', 23, 71, 37, 90, 0 }, { 'S', 50, 0, 100, 100, 0 }, { 'K', 50, 0, 65, 15, 0 }, { 'J', 65, 0, 100, 100, 'd' } };
static const OutBox OUT_GLASSM05SKIRT[] = { { 'L', 0, 0, 100, 50, 'n' }, { 'O', 0, 55, 100, 100, 0 }, { 'K', 9, 64, 47, 88, 'e' } };
static const OutBox OUT_HAUSFRAU[] = { { 'N', 0, 0, 100, 100, 'n' }, { 'J', 0, 0, 100, 100, 'v' }, { 'F', 0, 39, 13, 69, 0 }, { 'K', 37, 65, 53, 83, 'n' } };
static const OutBox OUT_POOLM05[] = { { 'N', 0, 0, 100, 100, 0 }, { 'S', 0, 0, 40, 100, 'l' }, { 'h', 38, 0, 72, 12, 'n' }, { 'H', 37, 73, 100, 100, 'l' } };
static const OutBox OUT_TRACKSUIT[] = { { 'N', 0, 0, 100, 100, 0 }, { 'L', 0, 0, 30, 50, 'n' }, { 'J', 0, 49, 53, 100, 'n' }, { 'F', 36, 35, 60, 55, 'v' }, { 'F', 29, 29, 36, 50, 'v' }, { 'H', 51, 67, 61, 100, 'l' }, { 'K', 44, 0, 56, 12, 'n' }, { 'K', 94, 37, 100, 51, 'n' } };
static const OutBox OUT_PARTYBODY[] = { { 'N', 0, 0, 100, 100, 'n' }, { 'J', 0, 0, 100, 100, 'v' }, { 'J', 54, 14, 100, 26, 'w' }, { 'F', 0, 39, 13, 69, 0 } };
static const OutBox OUT_PARTYDRESS[] = { { 'J', 0, 0, 100, 51, 'n' }, { 'L', 0, 51, 100, 100, 'n' } };
static const OutBox OUT_SWIM[] = { { 'N', 0, 0, 100, 100, 'n' }, { 'J', 0, 0, 100, 100, 'r' }, { 'F', 0, 40, 13, 69, 'v' } };
static const OutBox OUT_LEAVE[] = { { 'K', 0, 0, 100, 100, 'n' } };
static const OutBox OUT_GOWNBODY[] = { { 'N', 0, 0, 100, 100, 'n' }, { 'J', 54, 80, 93, 100, 'v' }, { 'F', 0, 39, 13, 69, 'v' } };
static const OutBox OUT_BRIDEBODY[] = { { 'N', 0, 0, 100, 100, 'n' }, { 'J', 54, 0, 100, 50, 'w' }, { 'J', 92, 50, 100, 100, 'w' }, { 'J', 54, 80, 100, 100, 'w' }, { 'F', 0, 39, 13, 69, 'v' } };
static const OutBox OUT_GOTH[] = { { 'N', 0, 0, 100, 100, 'n' }, { 'J', 17, 0, 48, 12, 'd' }, { 'J', 54, 0, 100, 37, 'd' }, { 'J', 54, 59, 100, 100, 0 }, { 'F', 41, 47, 54, 98, 'v' }, { 'F', 0, 39, 13, 69, 'v' } };
static const OutBox OUT_LADY[] = { { 'N', 0, 0, 100, 100, 0 }, { 'J', 0, 0, 45, 38, 'n' }, { 'J', 45, 0, 67, 100, 'n' }, { 'S', 73, 87, 92, 100, 'y' }, { 'K', 73, 87, 92, 100, 'l' }, { 'F', 0, 39, 8, 70, 'v' }, { 'F', 20, 36, 27, 50, 'v' }, { 'F', 27, 81, 46, 100, 'v' } };
static const OutBox OUT_TOURISTF12[] = { { 'N', 0, 0, 100, 100, 0 }, { 'L', 0, 0, 30, 50, 0 }, { 'J', 0, 50, 52, 100, 0 }, { 'S', 52, 68, 62, 100, 0 }, { 'J', 45, 14, 56, 36, 0 }, { 'K', 44, 0, 57, 13, 'n' }, { 'N', 30, 0, 45, 31, 'n' }, { 'F', 28, 30, 36, 50, 'v' }, { 'F', 36, 35, 60, 55, 'v' }, { 'K', 93, 40, 100, 52, 'n' } };
static const OutBox OUT_SCAR[] = { { 'G', 0, 0, 50, 46, 0 }, { 'S', 0, 46, 50, 100, 0 }, { 'T', 17, 46, 25, 100, 0 }, { 'J', 50, 0, 100, 100, 'n' } };
static const OutBox OUT_WHEELGUY[] = { { 'N', 0, 0, 50, 45, 0 }, { 'S', 0, 44, 50, 100, 0 }, { 'T', 25, 44, 36, 60, 0 }, { 'T', 37, 44, 49, 90, 0 }, { 'J', 50, 0, 100, 100, 'n' } };
static const OutBox OUT_DANCER[] = { { 'N', 0, 0, 100, 100, 'n' }, { 'M', 0, 10, 56, 40, 'y' }, { 'M', 41, 39, 54, 100, 0 }, { 'M', 38, 73, 54, 100, 0 }, { 'M', 55, 0, 100, 12, 'y' }, { 'M', 92, 53, 100, 100, 0 }, { 'J', 0, 10, 56, 40, 'v' }, { 'J', 55, 0, 100, 12, 'v' }, { 'J', 54, 80, 93, 100, 'v' }, { 'J', 92, 53, 100, 100, 'v' }, { 'F', 0, 39, 13, 69, 'v' } };
static const OutBox OUT_DANCERSKIRT[] = { { 'J', 0, 0, 100, 100, 'n' }, { 'M', 0, 0, 100, 21, 0 }, { 'J', 0, 0, 100, 21, 'v' } };
static const OutBox OUT_GOWN[] = { { 'J', 0, 0, 100, 100, 'n' } };
static const OutBox OUT_BIRD[] = { { 'J', 0, 0, 100, 100, 'n' }, { 'K', 22, 1, 50, 30, 'n' }, { 'K', 50, 17, 58, 37, 'n' }, { 'K', 50, 45, 100, 69, 'n' }, { 'K', 55, 69, 100, 100, 'n' } };
static const OutBox OUT_BIRDLEGS[] = { { 'L', 0, 0, 60, 100, 'n' }, { 'F', 60, 0, 100, 100, 'n' } };
static const OutBox OUT_VESTACC[] = { { 'J', 0, 0, 100, 100, 'n' } };
static const OutBox OUT_WAITER[] = { { 'G', 0, 0, 50, 44, 0 }, { 'H', 0, 44, 30, 91, 0 }, { 'K', 0, 91, 30, 100, 0 }, { 'M', 13, 91, 30, 100, 0 }, { 'J', 30, 44, 50, 100, 0 }, { 'J', 50, 0, 100, 100, 0 }, { 'M', 50, 80, 73, 100, 0 } };
static const OutBox OUT_WAITERVIP[] = { { 'G', 0, 0, 50, 43, 0 }, { 'K', 0, 43, 30, 55, 0 }, { 'H', 0, 55, 17, 84, 0 }, { 'K', 0, 84, 17, 100, 0 }, { 'N', 17, 55, 30, 75, 0 }, { 'J', 17, 75, 30, 100, 0 }, { 'J', 30, 43, 50, 100, 0 }, { 'J', 50, 0, 100, 100, 0 } };
static const OutBox OUT_WEDBOSS[] = { { 'N', 0, 0, 50, 46, 0 }, { 'S', 0, 44, 50, 100, 'n' }, { 'M', 24, 43, 50, 50, 0 }, { 'N', 23, 50, 36, 71, 0 }, { 'K', 36, 56, 50, 90, 0 }, { 'J', 50, 0, 100, 100, 'n' } };
static const OutBox OUT_WORK[] = { { 'G', 0, 0, 84, 56, 'n' }, { 'G', 84, 0, 100, 38, 'n' }, { 'N', 0, 55, 62, 100, 0 } };

// by the name of the material, without "Characters/"
static const struct Outfit {
    const char* name;
    const OutBox* box;
    int n;
} OUTFITS[] = {
    { "M00/Accessories_Civilian_Transp", OUT_GLASS, 2 },
    { "M00/Accessories_Redneck_Transp", OUT_CAPM00, 2 },
    { "M00/Accessories_Sunglasses", OUT_GLASS, 2 },
    { "M00/BikiniGirl_01_Body", OUT_BIKINI, 2 },
    { "M00/Chemist_01_LEGS", OUT_LEGS, 4 },
    { "M00/Chemist_01_TORSO", OUT_SUIT, 3 },
    { "M00/Gangster01_Torso02", OUT_GANG02, 4 },
    { "M00/GangsterBoss_01_Legs", OUT_LEGS, 4 },
    { "M00/GangsterBoss_01_Legs_color01", OUT_LEGS, 4 },
    { "M00/GangsterBoss_01_Torso", OUT_GUARD, 4 },
    { "M00/GangsterBoss_01_Torso_color01", OUT_GUARD, 4 },
    { "M00/Gangster_01_Legs01", OUT_JEANS, 2 },
    { "M00/Gangster_01_Legs01_color01", OUT_JEANS, 2 },
    { "M00/Gangster_01_Torso01", OUT_GANG01, 5 },
    { "M00/Lawyer_01_TORSO", OUT_LAWYER, 4 },
    { "M00/MrSwingKing_01_LEGS", OUT_LEGS, 4 },
    { "M00/MrSwingKing_01_LEGS_color02", OUT_LEGS, 4 },
    { "M00/MrSwingKing_01_TORSO", OUT_LAWYER, 4 },
    { "M00/MrSwingKing_01_TORSO_color01", OUT_LAWYER, 4 },
    { "M00/MrSwingKing_01_TORSO_color03", OUT_LAWYER, 4 },
    { "M00/MrSwingKing_01_TORSO_color04", OUT_LAWYER, 4 },
    { "M00/Secretary_01_BODY", OUT_SECBODY, 2 },
    { "M00/Secretary_01_Dress", OUT_SECDRESS, 2 },
    { "M01/CivilianTouristFemale_01_BODY", OUT_TOURISTF, 9 },
    { "M01/CivilianTouristFemale_01_BODY_color01", OUT_TOURISTF, 9 },
    { "M01/CivilianTouristFemale_01_BODY_color02", OUT_TOURISTF, 9 },
    { "M01/CivilianTouristFemale_01_BODY_color03", OUT_TOURISTF, 9 },
    { "M01/CivilianTouristFemale_01_BODY_color04", OUT_TOURISTF, 9 },
    { "M01/Accessories_Civilian", OUT_HATS2, 2 },
    { "M01/Accessories_Civilian_Transp", OUT_CAPGLASSM01, 5 },
    { "M01/Accessories_Sunglasses", OUT_CAPGLASSM01, 5 },
    { "M01/ChileanGuard_01_LEGS", OUT_JEANS, 2 },
    { "M01/ChileanGuard_01_TORSO", OUT_SHIRTPLAIN, 4 },
    { "M01/ChileanGuard_01_TORSO_arms", OUT_SHIRTPLAIN, 4 },
    { "M01/ChileanGuard_01_TORSO_color1", OUT_SHIRTPLAIN, 4 },
    { "M01/CivilianTouristMale_01_LEGS", OUT_LEGS, 4 },
    { "M01/CivilianTouristMale_01_LEGS_Beige", OUT_LEGS, 4 },
    { "M01/CivilianTouristMale_01_LEGS_Brown", OUT_LEGS, 4 },
    { "M01/CivilianTouristMale_01_TORSO", OUT_SHIRT, 8 },
    { "M01/CivilianTouristMale_01_TORSO_Blue", OUT_SHIRT, 8 },
    { "M01/CivilianTouristMale_01_TORSO_Yellow", OUT_SHIRT, 8 },
    { "M01/DonChileanSon_01_TORSO", OUT_SHIRT, 8 },
    { "M01/DonChileanSon_01_TORSO_color01", OUT_SHIRT, 8 },
    { "M01/DonChilean_01_LEGS", OUT_LEGS, 4 },
    { "M01/DonChilean_01_TORSO", OUT_MOVIESTAR, 4 },
    { "M01/DonChilean_01_TORSO_hands", OUT_MOVIESTAR, 4 },
    { "M01/DonChilean_01_TORSO_pink", OUT_MOVIESTAR, 4 },
    { "M01/DrugLabWorker_01_LEGS", OUT_JEANS, 2 },
    { "M01/DrugLabWorker_01_TORSO", OUT_DRUGLAB, 6 },
    { "M01/DrugLabWorker_01_TORSO_color01", OUT_DRUGLAB, 6 },
    { "M01/MovieStarAgent_01_LEGS", OUT_LEGS, 4 },
    { "M01/MovieStarAgent_01_TORSO", OUT_SHIRT, 8 },
    { "M01/MovieStar_01_LEGS_Grey", OUT_LEGS, 4 },
    { "M01/MovieStar_01_TORSO", OUT_MOVIESTAR, 4 },
    { "M01/MovieStar_01_TORSO_Grey", OUT_MOVIESTAR, 4 },
    { "M01/MovieStar_01_TORSO_Red", OUT_MOVIESTAR, 4 },
    { "M01/Soldier_01_Hat", OUT_HAT, 1 },
    { "M01/Soldier_01_Legs", OUT_SOLDIERLEGS, 5 },
    { "M01/Soldier_01_Legs_Khaki", OUT_SOLDIERLEGS, 5 },
    { "M01/Soldier_01_Shirt_Khaki", OUT_ALLJ, 1 },
    { "M01/Soldier_01_Torso", OUT_SOLDIER, 4 },
    { "M01/Soldier_01_Torso_Khaki", OUT_SOLDIER, 4 },
    { "M01/Soldier_01_Torso_arms", OUT_SOLDIER, 4 },
    { "M01/TVCrewMale_01_LEGS", OUT_JEANS, 2 },
    { "M01/TVCrewMale_01_TORSO", OUT_TVCREW, 4 },
    { "M01/TVCrewMale_01_TORSO_Color01", OUT_TVCREW, 4 },
    { "M02/Accessories_Civilian_Transp", OUT_GLASS, 2 },
    { "M02/Accessories_SantaCap", OUT_SANTACAP, 3 },
    { "M02/BodyGuard_SunGlasses", OUT_GLASS, 2 },
    { "M02/Bodyguard_01_Legs", OUT_LEGS, 4 },
    { "M02/Bodyguard_01_Legs_Black", OUT_LEGS, 4 },
    { "M02/Bodyguard_01_Torso", OUT_GUARD, 4 },
    { "M02/Bodyguard_01_Torso_Black", OUT_GUARD, 4 },
    { "M02/Bodyguard_01_Torso_Red", OUT_GUARD, 4 },
    { "M02/GuestMale_01_Legs", OUT_LEGS, 4 },
    { "M02/GuestMale_01_Legs_Black", OUT_LEGS, 4 },
    { "M02/GuestMale_01_Torso", OUT_GUESTM02, 7 },
    { "M02/GuestMale_01_Torso_Black", OUT_GUESTM02, 7 },
    { "M02/GuestMale_01_Torso_Brown", OUT_GUESTM02, 7 },
    { "M02/GuestMale_01_Torso_Red", OUT_GUESTM02, 7 },
    { "M02/Nude_01_Legs_Black", OUT_SHORTS, 2 },
    { "M02/Nude_01_Legs_Blue", OUT_SHORTS, 2 },
    { "M02/Nude_01_Legs_Green", OUT_SHORTS, 2 },
    { "M02/Nude_01_Legs_Red", OUT_SHORTS, 2 },
    { "M02/Photographer_01_Legs", OUT_JEANS, 2 },
    { "M02/Photographer_01_Torso", OUT_SHIRTPLAIN, 4 },
    { "M02/Photographer_01_Torso_color01", OUT_SHIRTPLAIN, 4 },
    { "M02/PornBoss_01_TORSO", OUT_PORNBOSS, 5 },
    { "M02/Santa_01_BODY", OUT_SANTA, 10 },
    { "M02/Sweetheart_01_Body", OUT_SWIM, 3 },
    { "M02/Sweetheart_Swimsuit_01_Body", OUT_SWIM, 3 },
    { "M02/Sweetheart_Swimsuit_02_Body", OUT_SWIM, 3 },
    { "M02/Vip_Sign", OUT_LEAVE, 1 },
    { "M02/Waiter_Legs", OUT_LEGS, 4 },
    { "M02/Waiter_Torso", OUT_WAITER, 7 },
    { "M03/ShowerGirl_01_BODY", OUT_SKIN, 1 },
    { "M03/OperaSinger_01_TORSO", OUT_OPERASINGER, 9 },
    { "M03/Accessories_Civilian", OUT_TOURISTM03, 3 },
    { "M03/CivilianTouristFemale_01_BODY", OUT_TOURISTF3, 9 },
    { "M03/CivilianTouristFemale_01_BODY_color01", OUT_TOURISTF3, 9 },
    { "M03/CivilianTouristFemale_01_BODY_color02", OUT_TOURISTF3, 9 },
    { "M03/CivilianTouristFemale_01_BODY_color04", OUT_TOURISTF3, 9 },
    { "M03/CivilianTouristFemale_01_BODY_color05", OUT_TOURISTF3, 9 },
    { "M08/CivilianTouristFemale_01_BODY", OUT_TOURISTF3, 9 },
    { "M08/CivilianTouristFemale_01_BODY_color01", OUT_TOURISTF3, 9 },
    { "M08/CivilianTouristFemale_01_BODY_color02", OUT_TOURISTF3, 9 },
    { "M10/CivilianTouristFemale_01_BODY", OUT_TOURISTF3, 9 },
    { "M10/CivilianTouristFemale_01_BODY_color01", OUT_TOURISTF3, 9 },
    { "M10/CivilianTouristFemale_01_BODY_color02", OUT_TOURISTF3, 9 },
    { "M03/Accessories_Civilian_Transp", OUT_GLASSM10, 3 },
    { "M03/Accessories_Opera", OUT_OPERAACC, 2 },
    { "M03/Assistant_01_TORSO_color", OUT_SHIRT, 8 },
    { "M03/BodyGuard_01_LEGS", OUT_LEGS, 4 },
    { "M03/BodyGuard_01_TORSO", OUT_GUARD, 4 },
    { "M03/BodyGuard_01_sunglasses", OUT_GLASSM10, 3 },
    { "M03/CivilianTouristMale_01_LEGS", OUT_LEGS, 4 },
    { "M03/CivilianTouristMale_01_LEGS_Color", OUT_LEGS, 4 },
    { "M03/CivilianTouristMale_01_LEGS_brown", OUT_LEGS, 4 },
    { "M03/CivilianTouristMale_01_TORSO", OUT_SHIRT, 8 },
    { "M03/CivilianTouristMale_01_TORSO_color", OUT_SHIRT, 8 },
    { "M03/CivilianTouristMale_01_TORSO_pastel", OUT_SHIRT, 8 },
    { "M03/EmbassySecretary_01_LEGS", OUT_LEGS, 4 },
    { "M03/EmbassySecretary_01_TORSO", OUT_EMBASSY, 4 },
    { "M03/GuardOperaMale_01_Accessories", OUT_SECURITY, 5 },
    { "M03/GuardOperaMale_01_TORSO", OUT_UNIFORM, 14 },
    { "M03/OperaSinger_01_LEGS", OUT_SINGERLEGS, 3 },
    { "M03/OperaWorker_01_TORSO", OUT_OVERALLM03, 13 },
    { "M03/OperaWorker_01_TORSO_color", OUT_OVERALLM03, 13 },
    { "M03/OperaWorker_01_TORSO_color2", OUT_OVERALLM03, 13 },
    { "M03/OperaWorker_ARMS", OUT_WORK, 3 },
    { "M03/OperaWorker_Accessories", OUT_CAP2, 2 },
    { "M03/OperaWorker_Accessories_color01", OUT_CAP2, 2 },
    { "M04/Accessories_Civilian", OUT_GLASS, 2 },
    { "M04/Accessories_Civilian_Transp", OUT_GLASS, 2 },
    { "M04/AgentSmith_01_LEGS", OUT_SMITHLEGS, 2 },
    { "M04/AgentSmith_01_TORSO", OUT_ARM, 2 },
    { "M04/BodyguardPatient_01_Body", OUT_PATIENT, 4 },
    { "M04/BodyguardPatient_01_Legs", OUT_LEGS, 4 },
    { "M04/BodyguardPatient_01_Legs_color01", OUT_LEGS, 4 },
    { "M04/BodyguardPatient_02_Body", OUT_PATIENT, 4 },
    { "M04/BodyguardPatient_03_Body", OUT_PATIENT, 4 },
    { "M04/CivilianMale_01_LEGS", OUT_LEGS, 4 },
    { "M04/CivilianMale_01_LEGS_Color", OUT_LEGS, 4 },
    { "M04/CivilianMale_01_LEGS_brown", OUT_LEGS, 4 },
    { "M04/CivilianMale_01_TORSO", OUT_SHIRT, 8 },
    { "M04/CivilianMale_01_TORSO_color", OUT_SHIRT, 8 },
    { "M04/CivilianMale_01_TORSO_pastel", OUT_SHIRT, 8 },
    { "M04/CivilianPatientMale_01_Body_Blue", OUT_PATIENT, 4 },
    { "M04/CivilianPatientMale_01_Body_Green", OUT_PATIENT, 4 },
    { "M04/CivilianPatientMale_01_Body_Red", OUT_PATIENT, 4 },
    { "M04/CivilianPatientMale_01_Body_White", OUT_PATIENT, 4 },
    { "M04/GuardHospitalMale_01_Accessories", OUT_SECURITY, 5 },
    { "M04/GuardHospitalMale_01_TORSO", OUT_UNIFORMID, 15 },
    { "M04/GuardHospitalMale_01_TORSO_Color02", OUT_UNIFORMID, 15 },
    { "M04/Therapist_01_LEGS", OUT_LEGS, 4 },
    { "M04/Therapist_01_LEGS_Color_01", OUT_LEGS, 4 },
    { "M04/Therapist_01_TORSO", OUT_THERAPIST, 6 },
    { "M05/Accessories_Civilian_Transp", OUT_GLASSM05SKIRT, 3 },
    { "M05/BodyGuard_01_sunglasses", OUT_GLASSM05SKIRT, 3 },
    { "M05/BodyguardFBI_01_Legs", OUT_LEGS, 4 },
    { "M05/BodyguardFBI_01_Legs_color01", OUT_LEGS, 4 },
    { "M05/BodyguardFBI_01_Torso", OUT_GUARD, 4 },
    { "M05/BodyguardFBI_01_Torso_color01", OUT_GUARD, 4 },
    { "M05/BodyguardFBI_01_Torso_color02", OUT_GUARD, 4 },
    { "M05/CatererMale_01_Legs", OUT_LEGS, 4 },
    { "M05/CatererMale_01_Torso", OUT_VESTM05, 8 },
    { "M05/Clown_01_Legs", OUT_CLOWNLEGS, 2 },
    { "M05/Clown_01_Torso", OUT_CLOWN, 5 },
    { "M05/GarbageMan_01_Accessories", OUT_CAP52, 1 },
    { "M05/GarbageMan_01_Arms", OUT_WORK, 3 },
    { "M05/GarbageMan_01_Torso", OUT_OVERALL, 13 },
    { "M05/Jogger_01_Legs", OUT_JOGGER, 2 },
    { "M05/PoolCleaner_01_Legs", OUT_SHORTS, 2 },
    { "M05/PoolCleaner_01_Torso", OUT_POOLM05, 4 },
    { "M05/Hausfrau_01_Body", OUT_HAUSFRAU, 4 },
    { "M05/TouristFemale_01_Body", OUT_TRACKSUIT, 8 },
    { "M05/TouristFemale_02_Body", OUT_TRACKSUIT, 8 },
    { "M05/TouristFemale_03_Body", OUT_TRACKSUIT, 8 },
    { "M05/Witness_01_LEGS", OUT_SHORTS, 2 },
    { "M05/Witness_01_TORSO", OUT_SHIRT, 8 },
    { "M06/CivilianPartyGuestFemale_01_Torso", OUT_PARTYBODY, 4 },
    { "M06/AssassinCostumeFemale_01_TORSO", OUT_PARTYBODY, 4 },
    { "M06/CivilianPartyGuestFemale_01_Dress", OUT_PARTYDRESS, 2 },
    { "M06/CivilianPartyGuestFemale_01_Dress_color01", OUT_PARTYDRESS, 2 },
    { "M06/CivilianPartyGuestFemale_01_Dress_color02", OUT_PARTYDRESS, 2 },
    { "M06/CivilianPartyGuestFemale_01_Dress_color03", OUT_PARTYDRESS, 2 },
    { "M06/CivilianPartyGuestFemale_01_Dress_color04", OUT_PARTYDRESS, 2 },
    { "M06/AssassinCostumeMale_01_TORSO", OUT_BIRD, 5 },
    { "M06/AssassinCostumeMale_01_TORSO_color", OUT_BIRD, 5 },
    { "M06/AssassinCostumeMale_01_TORSO_orange", OUT_BIRD, 5 },
    { "M06/AssassinCostumeMale_01_TORSO_color01", OUT_BIRD, 5 },
    { "M06/AssassinLeader_01_TORSO", OUT_BIRD, 5 },
    { "M06/AssassinCostumeMale_01_LEGS", OUT_BIRDLEGS, 2 },
    { "M06/AssassinCostumeMale_01_LEGS_orange", OUT_BIRDLEGS, 2 },
    { "M06/AssassinLeader_01_LEGS_color", OUT_BIRDLEGS, 2 },
    { "M06/Accessories_Civilian_Transp", OUT_GLASSM06, 4 },
    { "M06/Accessories_Civilian_Transp_Blue", OUT_GLASSM06, 4 },
    { "M06/Accessories_Civilian_Transp_black", OUT_GLASSM06, 4 },
    { "M06/Accessories_Civilian_Transp_color01", OUT_GLASSM06, 4 },
    { "M06/Accessories_Civilian_Transp_yellow", OUT_GLASSM06, 4 },
    { "M06/Accessories_Masks", OUT_HATS2, 2 },
    { "M06/CivilianPartyGuestMale_01_LEGS", OUT_JEANS, 2 },
    { "M06/CivilianPartyGuestMale_01_TORSO", OUT_SHIRTPLAIN, 4 },
    { "M06/CivilianPartyGuestMale_02_LEGS", OUT_JEANS, 2 },
    { "M06/CivilianPartyGuestMale_02_TORSO", OUT_SHIRTPLAIN, 4 },
    { "M06/CivilianPartyGuestMale_03_LEGS", OUT_JEANS, 2 },
    { "M06/CivilianPartyGuestMale_03_TORSO", OUT_SHIRTPLAIN, 4 },
    { "M06/CivilianPartyGuestMale_04_LEGS", OUT_JEANS, 2 },
    { "M06/CivilianPartyGuestMale_04_TORSO", OUT_SHIRTPLAIN, 4 },
    { "M06/CivilianPartyGuestMale_05_TORSO", OUT_SHIRTPLAIN, 4 },
    { "M06/CivilianPartyGuestMale_06_TORSO", OUT_SHIRTPLAIN, 4 },
    { "M06/PoliceMale_01_Accessories", OUT_SECURITY, 5 },
    { "M06/PoliceMale_01_Body", OUT_UNIFORM, 14 },
    { "M06/PoliceMale_01_Body_color01", OUT_UNIFORM, 14 },
    { "M06/PoliticianMale_01_LEGS", OUT_LEGS, 4 },
    { "M06/PoliticianMale_01_Legs_Black", OUT_LEGS, 4 },
    { "M06/PoliticianMale_01_TORSO", OUT_POLITIC, 5 },
    { "M06/PoliticianMale_01_Torso_Black", OUT_POLITIC, 5 },
    { "M06/PoliticianMale_01_Torso_Shirt", OUT_POLITIC, 5 },
    { "M06/Waiter_01_Access", OUT_MASK, 2 },
    { "M08/Accessories_Civilian_Transp", OUT_GLASS, 2 },
    { "M08/Accessories_redneck", OUT_VESTACC, 1 },
    { "M08/Accessories_redneck_transp", OUT_CAPGLASSM08, 4 },
    { "M08/Accessories_sailor_hat", OUT_SAILOR, 1 },
    { "M08/BoatGangBoss_01_LEGS", OUT_BOATLEGS, 4 },
    { "M08/BoatGangBoss_01_TORSO", OUT_BOATBOSS, 4 },
    { "M08/BoatGangMember_01_LEGS", OUT_JEANS, 2 },
    { "M08/BoatGangMember_01_LEGS_Dark", OUT_JEANS, 2 },
    { "M08/BoatGangMember_01_TORSO", OUT_TANK, 5 },
    { "M08/BoatGangMember_01_TORSO_Color01", OUT_TANK, 5 },
    { "M08/CivilianPartyGuestFemale_01_Torso", OUT_GOWNBODY, 3 },
    { "M08/CivilianPartyGuestFemale_01_Dress", OUT_GOWN, 1 },
    { "M08/CivilianPartyGuestFemale_01_Dress_color01", OUT_GOWN, 1 },
    { "M08/CivilianPartyGuestFemale_01_Dress_color02", OUT_GOWN, 1 },
    { "M08/CivilianPartyGuestMale_01_LEGS", OUT_LEGS, 4 },
    { "M08/CivilianPartyGuestMale_01_TORSO", OUT_PARTYM08, 7 },
    { "M08/CivilianTouristMale_01_LEGS", OUT_LEGS, 4 },
    { "M08/CivilianTouristMale_01_LEGS_Brown", OUT_LEGS, 4 },
    { "M08/CivilianTouristMale_01_TORSO", OUT_SHIRTM08, 6 },
    { "M08/CivilianTouristMale_01_TORSO_Blue", OUT_SHIRTM08, 6 },
    { "M08/CivilianTouristMale_01_TORSO_Green", OUT_SHIRTM08, 6 },
    { "M08/CivilianTouristMale_01_TORSO_Yellow", OUT_SHIRTM08, 6 },
    { "M08/CrewEngine_01_LEGS", OUT_JEANS, 2 },
    { "M08/CrewEngine_01_TORSO", OUT_CREW, 10 },
    { "M08/CrewEngine_01_TORSO_color01", OUT_CREW, 10 },
    { "M08/WaiterVIP_01_LEGS", OUT_LEGS, 4 },
    { "M08/WaiterVIP_01_LEGS_color01", OUT_LEGS, 4 },
    { "M08/WaiterVIP_01_TORSO", OUT_WAITERVIP, 8 },
    { "M09/Accessories_Civilian_Transp", OUT_GLASS, 2 },
    { "M09/Accessories_redneck", OUT_VESTACC, 1 },
    { "M09/Accessories_redneck_transp", OUT_CAPGLASS, 6 },
    { "M09/Accessories_redneck_transp_color01", OUT_CAPGLASS, 6 },
    { "M09/BlackWidow_01_BODY", OUT_BRIDEBODY, 5 },
    { "M09/BlackWidow_01_Dress", OUT_GOWN, 1 },
    { "M09/CatererMale_01_LEGS", OUT_LEGS, 4 },
    { "M09/CatererMale_01_TORSO", OUT_VEST, 8 },
    { "M09/CivilianRedneckGuestFemale_01_BODY", OUT_GOWNBODY, 3 },
    { "M09/CivilianRedneckGuestFemale_01_DRESS", OUT_GOWN, 1 },
    { "M09/CivilianRedneckGuestFemale_01_DRESS_Black", OUT_GOWN, 1 },
    { "M09/CivilianRedneckGuestFemale_01_DRESS_color01", OUT_GOWN, 1 },
    { "M09/CivilianRedneckGuestMale_01_LEGS", OUT_JEANS, 2 },
    { "M09/CivilianRedneckGuestMale_01_TORSO", OUT_TANK, 5 },
    { "M09/CrabGangGroom_01_LEGS", OUT_JEANS, 2 },
    { "M09/CrabGangGroom_01_TORSO", OUT_SUITBOW, 4 },
    { "M09/EliteWeddingGangMember_01_LEGS", OUT_LEGS, 4 },
    { "M09/EliteWeddingGangMember_01_TORSO", OUT_ELITEWED, 5 },
    { "M09/EliteWeddingGangMember_01_sunglasses", OUT_CAPGLASS, 6 },
    { "M09/PriestRedneck_01_LEGS", OUT_PRIESTLEGS, 1 },
    { "M09/PriestRedneck_01_TORSO", OUT_PRIEST, 7 },
    { "M09/WeddingGangBoss_01_LEGS", OUT_LEGS, 4 },
    { "M09/WeddingGangBoss_01_TORSO", OUT_WEDBOSS, 6 },
    { "M09/WeddingGangMember_01_LEGS", OUT_JEANS, 2 },
    { "M09/WeddingGangMember_01_LEGS_color01", OUT_JEANS, 2 },
    { "M09/WeddingGangMember_01_LEGS_color02", OUT_JEANS, 2 },
    { "M09/WeddingGangMember_01_TORSO", OUT_BRACES, 8 },
    { "M09/WeddingGangMember_01_TORSO_color01", OUT_BRACES, 8 },
    { "M09/WeddingGangMember_01_TORSO_color02", OUT_BRACES, 8 },
    { "M09/WeddingGangMember_01_TORSO_color03", OUT_BRACES, 8 },
    { "M10/Accessories_Civilian_Transp", OUT_GLASSM10, 3 },
    { "M10/Afrikaner_01_Legs", OUT_JEANS, 2 },
    { "M10/Afrikaner_01_Torso", OUT_AFRIKANER, 4 },
    { "M10/BodyGuardSheik_SunGlasses", OUT_GLASSM10, 3 },
    { "M10/BodyguardSheik_01_LEGS", OUT_LEGS, 4 },
    { "M10/BodyguardSheik_01_TORSO", OUT_GUARD, 4 },
    { "M10/CasinoStaffMale_01_LEGS", OUT_LEGS, 4 },
    { "M10/CasinoStaffMale_01_TORSO", OUT_VEST, 8 },
    { "M10/CivilianTouristMale_01_LEGS", OUT_LEGS, 4 },
    { "M10/CivilianTouristMale_01_LEGS_Black", OUT_LEGS, 4 },
    { "M10/CivilianTouristMale_01_LEGS_Brown", OUT_LEGS, 4 },
    { "M10/CivilianTouristMale_01_TORSO", OUT_SHIRT, 8 },
    { "M10/CivilianTouristMale_01_TORSO_Beige", OUT_SHIRT, 8 },
    { "M10/CivilianTouristMale_01_TORSO_Pink", OUT_SHIRT, 8 },
    { "M10/CivilianTouristMale_01_TORSO_Yellow", OUT_SHIRT, 8 },
    { "M10/CivilianTouristMale_01_TORSO_color01", OUT_SHIRT, 8 },
    { "M10/GuardCasinoMale_01_Accessories", OUT_SECURITY, 5 },
    { "M10/GuardCasinoMale_01_TORSO", OUT_UNIFORM, 14 },
    { "M10/Scientist_01_LEGS", OUT_LEGS, 4 },
    { "M10/Scientist_01_TORSO", OUT_SCIENTIST, 3 },
    { "M10/Sheik_01_Accessories", OUT_SHEIKACC, 4 },
    { "M10/Sheik_01_Glasses", OUT_SHEIKACC, 4 },
    { "M10/Sheik_01_TORSO", OUT_SHEIK, 5 },
    { "M10/WaiterCasinoFemale_01_Dress", OUT_DANCERSKIRT, 3 },
    { "M10/WaiterCasinoFemale_01_TORSO", OUT_DANCER, 11 },
    { "M11/GuestFemale_01_Dress_color01", OUT_GOWN, 1 },
    { "M11/GuestFemale_01_Dress_color02", OUT_GOWN, 1 },
    { "M11/GuestFemale_01_Torso", OUT_GOWNBODY, 3 },
    { "M11/PartyArranger01_torso", OUT_SWIM, 3 },
    { "M11/PartyArranger_01_dress", OUT_GOWN, 1 },
    { "M11/Partygirlgoth_01_Body", OUT_GOTH, 6 },
    { "M11/Guestmale_01_Legs", OUT_LEGS, 4 },
    { "M11/Guestmale_01_Legs_Red", OUT_LEGS, 4 },
    { "M11/Guestmale_01_Legs_black", OUT_LEGS, 4 },
    { "M11/Guestmale_01_torso", OUT_GUEST, 6 },
    { "M11/Guestmale_01_torso_Black_shiny_vest", OUT_GUEST, 6 },
    { "M11/Guestmale_01_torso_Black_vest", OUT_GUEST, 6 },
    { "M11/Guestmale_01_torso_Blue_vest", OUT_GUEST, 6 },
    { "M11/Guestmale_01_torso_Gold", OUT_GUEST, 6 },
    { "M11/Guestmale_01_torso_Gold2", OUT_GUEST, 6 },
    { "M11/Guestmale_01_torso_Red_vest", OUT_GUEST, 6 },
    { "M11/Guestmale_01_torso_yellow_vest", OUT_GUEST, 6 },
    { "M11/OfficeSecurity_01", OUT_UNIFORM, 14 },
    { "M11/OfficeSecurity_01_Accessories", OUT_SECURITY, 5 },
    { "M11/Partyguard_01_Legs", OUT_LEGS, 4 },
    { "M11/Partyguard_01_Torso", OUT_PARTYGUARD, 5 },
    { "M11/Partyguard_01_Torso_black", OUT_PARTYGUARD, 5 },
    { "M11/Partyguard_01_mask", OUT_PARTYGUARD, 5 },
    { "M11/Staff_01_Legs_blue", OUT_LEGS, 4 },
    { "M11/Staff_01_Legs_red", OUT_LEGS, 4 },
    { "M11/Staff_01_Torso", OUT_WAITER, 7 },
    { "M11/Staff_01_Torso_blue", OUT_WAITER, 7 },
    { "M11/Staff_01_Torso_red", OUT_WAITER, 7 },
    { "M11/Staff_01_shoes", OUT_LEGS, 4 },
    { "M12/Accessories_Civilian_Transp", OUT_GLASSM12, 3 },
    { "M12/BodyGuardSecretService_01_sunglasses", OUT_GLASSM12, 3 },
    { "M12/BodyguardSecretService_01_LEGS", OUT_LEGS, 4 },
    { "M12/BodyguardSecretService_01_TORSO", OUT_GUARD, 4 },
    { "M12/BodyguardSecretService_01_TORSO_color_01", OUT_GUARD, 4 },
    { "M12/BodyguardSecretService_01_TORSO_color_02", OUT_GUARD, 4 },
    { "M12/1stLady_01_BODY", OUT_LADY, 8 },
    { "M12/1stLady_01_BODY_color01", OUT_LADY, 8 },
    { "M12/CivilianTouristFemale_01_BODY", OUT_TOURISTF12, 10 },
    { "M12/CivilianTouristFemale_01_BODY_color01", OUT_TOURISTF12, 10 },
    { "M12/CivilianTouristFemale_01_BODY_color02", OUT_TOURISTF12, 10 },
    { "M12/CivilianTouristFemale_01_BODY_color03", OUT_TOURISTF12, 10 },
    { "M12/CivilianTouristFemale_01_BODY_color04", OUT_TOURISTF12, 10 },
    { "M12/CivilianTouristFemale_01_BODY_color05", OUT_TOURISTF12, 10 },
    { "M12/CivilianTouristFemale_01_BODY_color06", OUT_TOURISTF12, 10 },
    { "M12/Janitor_01_ARMS", OUT_WORK, 3 },
    { "M12/Janitor_01_ARMS_color1", OUT_WORK, 3 },
    { "M12/Janitor_01_Accessories", OUT_CAP2, 2 },
    { "M12/Janitor_01_Body", OUT_OVERALL, 13 },
    { "M12/Janitor_01_Body_color01", OUT_OVERALL, 13 },
    { "M12/MuseumStaffMale_01_TORSO", OUT_MUSEUM, 5 },
    { "M12/MuseumStaffMale_01_TORSO_color01", OUT_MUSEUM, 5 },
    { "M12/OfficeStaffSeniorMale_01_LEGS", OUT_LEGS, 4 },
    { "M12/OfficeStaffSeniorMale_01_TORSO", OUT_OFFICE, 6 },
    { "M12/SoldierUSMarine_01_LEGS", OUT_LEGS, 4 },
    { "M12/SoldierUSMarine_01_TORSO", OUT_MARINE, 8 },
    { "M13/Accessories_Civilian_Transp", OUT_CAPGLASS, 6 },
    { "M13/BodyGuard_01_sunglasses", OUT_CAPGLASS, 6 },
    { "M13/Bodyguard_01_LEGS", OUT_LEGS, 4 },
    { "M13/Bodyguard_01_TORSO", OUT_GUARD, 4 },
    { "M13/Bodyguard_01_TORSO_Color01", OUT_GUARD, 4 },
    { "M13/Journalist_01_Legs", OUT_LEGS, 4 },
    { "M13/Journalist_01_Torso", OUT_JOURNALIST, 5 },
    { "M13/Priest_01_LEGS", OUT_LEGS, 4 },
    { "M13/Priest_01_TORSO", OUT_PRIEST, 7 },
    { "M13/Scar_01_Legs", OUT_LEGS, 4 },
    { "M13/Scar_01_Torso", OUT_SCAR, 4 },
    { "M13/WheelchairGuy_01_Legs", OUT_LEGS, 4 },
    { "M13/WheelchairGuy_01_Torso", OUT_WHEELGUY, 5 },
    { "_Nude/Nude_01_TORSO", OUT_BARE, 1 },
    { "_Nude/Nude_01_TORSO_Black", OUT_BARE, 1 },
    { "_Nude/Nude_01_TORSO_Tan", OUT_BARE, 1 },
    { "_Nude/Nude_01_TORSO_redneck", OUT_BARE, 1 },
    { "_Nude/Nude_02_TORSO", OUT_BARE, 1 },
    { "_Nude/Nude_02_TORSO_Black", OUT_BARE, 1 },
    { "_Nude/Nude_02_TORSO_Tan", OUT_BARE, 1 },
    { "_Nude/Nude_Albino_TORSO", OUT_BARE, 1 },
    { "_Nude/Nude_01_LEGS", OUT_SHORTS, 2 },
    { "_Nude/Nude_01_LEGS_Asian", OUT_SHORTS, 2 },
    { "_Nude/Nude_01_LEGS_Black", OUT_SHORTS, 2 },
    { "_Nude/Nude_01_LEGS_Tan", OUT_SHORTS, 2 },
    { "_Nude/Nude_Albino_LEGS", OUT_SHORTS, 2 },
};

// clang-format on

// 0: not known, the general rule then (WearMain). The names are the game's own and stay where they are: remembered by their
// place.
static const Outfit* OutfitOf(const char* name) {
    static struct {
        const char* name;
        const Outfit* is;
    } known[256];

    auto& k = known[((u32)name >> 2) * 2654435761u >> 24];
    if (k.name == name) return k.is;
    k = { name, 0 };
    if (!strncmp(name, "Characters/", 11))
        for (const Outfit& o : OUTFITS)
            if (!_stricmp(o.name, name + 11)) k.is = &o;
    return k.is;
}
