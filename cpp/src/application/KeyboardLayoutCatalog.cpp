#include "KeyboardLayoutCatalog.h"

#include <algorithm>

namespace typing::application {
namespace {

// Glyph source: the standard layouts as normally built, checked against the key lists Typing.com shows (see the doc).
// The letter rows of AZERTY, Dvorak, Colemak, Hebrew and Türkçe F are the site's own page text. Punctuation positions
// are the least certain part. Canadienne, Swiss Français, Icelandic and Türkçe F are from memory of the standard
// layout and should be compared with the drawn keyboard before anyone relies on them.

constexpr GlyphRows usBase{{U"`1234567890-=", U"qwertyuiop[]\\", U"asdfghjkl;'", U"zxcvbnm,./"}};
constexpr GlyphRows usShifted{{U"~!@#$%^&*()_+", U"QWERTYUIOP{}|", U"ASDFGHJKL:\"", U"ZXCVBNM<>?"}};

// Bottom row shared by the Nordic and most other ISO layouts: an extra < > key, then Z..M , . -
constexpr std::u32string_view isoBottom = U"<zxcvbnm,.-";
constexpr std::u32string_view isoBottomShifted = U">ZXCVBNM;:_";
constexpr std::u32string_view qwertzBottom = U"<yxcvbnm,.-";
constexpr std::u32string_view qwertzBottomShifted = U">YXCVBNM;:_";

const std::array<GlyphLayout, 29> kLayouts{{
    // 2 British (PC): ISO, with the extra \ | key left of Z and the # ~ key before Enter.
    {"uk-pc", "British (PC)",
     {{U"`1234567890-=", U"qwertyuiop[]", U"asdfghjkl;'#", U"\\zxcvbnm,./"}},
     {{U"¬!\"£$%^&*()_+", U"QWERTYUIOP{}", U"ASDFGHJKL:@~", U"|ZXCVBNM<>?"}}},
    // 3 British: the US grid with £ on the 3 key.
    {"uk", "British",
     usBase,
     {{U"~!@£$%^&*()_+", usShifted.rows[1], usShifted.rows[2], usShifted.rows[3]}}},
    // 4 Canadian (English): Latin keys exactly US. So are Brazilian Pro (13) and the Latin modes of Japanese (21) and Chinese (22).
    {"ca-en", "Canadian (English)", usBase, usShifted},
    // 5 Canadienne (Français)
    {"ca-fr", "Canadienne (Français)",
     {{U"ù1234567890-=", U"qwertyuiop^çà", U"asdfghjkl;è", U"zxcvbnm,.é"}},
     {{U"Ù!\"/$%?&*()_+", U"QWERTYUIOP¨ÇÀ", U"ASDFGHJKL:È", U"ZXCVBNM'\"É"}}},
    // 6 Español (America Latina)
    {"es-latam", "Español (America Latina)",
     {{U"|1234567890'¿", U"qwertyuiop´+", U"asdfghjklñ{}", isoBottom}},
     {{U"°!\"#$%&/()=?¡", U"QWERTYUIOP¨*", U"ASDFGHJKLÑ[]", isoBottomShifted}}, true},
    // 7 Español (ISO)
    {"es", "Español (ISO)",
     {{U"º1234567890'¡", U"qwertyuiop`+", U"asdfghjklñ´ç", isoBottom}},
     {{U"ª!\"·$%&/()=?¿", U"QWERTYUIOP^*", U"ASDFGHJKLÑ¨Ç", isoBottomShifted}}, true},
    // 8 Français (AZERTY): digits need Shift; comma, semicolon, colon and ! are on the bottom row.
    {"fr", "Français (AZERTY)",
     {{U"²&é\"'(-è_çà)=", U"azertyuiop^$", U"qsdfghjklmù*", U"<wxcvbn,;:!"}},
     {{U"²1234567890°+", U"AZERTYUIOP¨£", U"QSDFGHJKLM%µ", U">WXCVBN?./§"}}, true},
    // 9 Italiano
    {"it", "Italiano",
     {{U"\\1234567890'ì", U"qwertyuiopè+", U"asdfghjklòàù", isoBottom}},
     {{U"|!\"£$%&/()=?^", U"QWERTYUIOPé*", U"ASDFGHJKLç°§", isoBottomShifted}}, true},
    // 10 Português (Portugal)
    {"pt", "Português (Portugal)",
     {{U"\\1234567890'«", U"qwertyuiop+´", U"asdfghjklçº~", isoBottom}},
     {{U"|!\"#$%&/()=?»", U"QWERTYUIOP*`", U"ASDFGHJKLÇª^", isoBottomShifted}}, true},
    // 11 Português (Brazil ABNT2): the semicolon has its own bottom-row key, and there is an extra / ? key.
    {"br-abnt2", "Português (Brazil ABNT2)",
     {{U"'1234567890-=", U"qwertyuiop´[", U"asdfghjklç~]", U"\\zxcvbnm,.;/"}},
     {{U"\"!@#$%¨&*()_+", U"QWERTYUIOP`{", U"ASDFGHJKLÇ^}", U"|ZXCVBNM<>:?"}}, true},
    // 12 Português (Brazil ABNT): ABNT2 without the extra / ? key.
    {"br-abnt", "Português (Brazil ABNT)",
     {{U"'1234567890-=", U"qwertyuiop´[", U"asdfghjklç~]", U"\\zxcvbnm,.;"}},
     {{U"\"!@#$%¨&*()_+", U"QWERTYUIOP`{", U"ASDFGHJKLÇ^}", U"|ZXCVBNM<>:"}}, true},
    // 13 Português (Brazilian Pro)
    {"br-pro", "Português (Brazilian Pro)", usBase, usShifted, true},
    // 14 Norwegian
    {"no", "Norwegian",
     {{U"|1234567890+\\", U"qwertyuiopå¨", U"asdfghjkløæ'", isoBottom}},
     {{U"§!\"#¤%&/()=?`", U"QWERTYUIOPÅ^", U"ASDFGHJKLØÆ*", isoBottomShifted}}, true},
    // 15 Dansk (Danish)
    {"da", "Dansk (Danish)",
     {{U"½1234567890+´", U"qwertyuiopå¨", U"asdfghjklæø'", isoBottom}},
     {{U"§!\"#¤%&/()=?`", U"QWERTYUIOPÅ^", U"ASDFGHJKLÆØ*", isoBottomShifted}}, true},
    // 16 Swedish
    {"sv", "Swedish",
     {{U"§1234567890+´", U"qwertyuiopå¨", U"asdfghjklöä'", isoBottom}},
     {{U"½!\"#¤%&/()=?`", U"QWERTYUIOPÅ^", U"ASDFGHJKLÖÄ*", isoBottomShifted}}, true},
    // 17 Finnish: identical to Swedish as Typing.com lists it.
    {"fi", "Finnish",
     {{U"§1234567890+´", U"qwertyuiopå¨", U"asdfghjklöä'", isoBottom}},
     {{U"½!\"#¤%&/()=?`", U"QWERTYUIOPÅ^", U"ASDFGHJKLÖÄ*", isoBottomShifted}}, true},
    // 18 Deutsch (QWERTZ)
    {"de", "Deutsch (QWERTZ)",
     {{U"^1234567890ß´", U"qwertzuiopü+", U"asdfghjklöä#", qwertzBottom}},
     {{U"°!\"§$%&/()=?`", U"QWERTZUIOPÜ*", U"ASDFGHJKLÖÄ'", qwertzBottomShifted}}, true},
    // 19 Swiss Deutsch (QWERTZ): the shifted ü ö ä keys give è é à.
    {"de-ch", "Swiss Deutsch (QWERTZ)",
     {{U"§1234567890'^", U"qwertzuiopü¨", U"asdfghjklöä$", qwertzBottom}},
     {{U"°+\"*ç%&/()=?`", U"QWERTZUIOPè!", U"ASDFGHJKLéà£", qwertzBottomShifted}}, true},
    // 20 Swiss Français (QWERTZ): the same keys with the accents the other way round.
    {"fr-ch", "Swiss Français (QWERTZ)",
     {{U"§1234567890'^", U"qwertzuiopè¨", U"asdfghjkléà$", qwertzBottom}},
     {{U"°+\"*ç%&/()=?`", U"QWERTZUIOPü!", U"ASDFGHJKLöä£", qwertzBottomShifted}}, true},
    // 21 Japanese: Latin keys as US (romaji); the kana printed on the keys are a drawing detail, not typed glyphs.
    {"ja", "Japanese (日本語)", usBase, usShifted},
    // 22 Chinese: Latin keys as US (pinyin).
    {"zh", "Chinese (中文)", usBase, usShifted},
    // 23 Croatian (QWERTZ)
    {"hr", "Croatian",
     {{U"¸1234567890'+", U"qwertzuiopšđ", U"asdfghjklčćž", qwertzBottom}},
     {{U"¨!\"#$%&/()=?*", U"QWERTZUIOPŠĐ", U"ASDFGHJKLČĆŽ", qwertzBottomShifted}}, true},
    // 24 Estonian
    {"et", "Estonian",
     {{U"ˇ1234567890+´", U"qwertyuiopüõ", U"asdfghjklöä'", isoBottom}},
     {{U"~!\"#¤%&/()=?`", U"QWERTYUIOPÜÕ", U"ASDFGHJKLÖÄ*", isoBottomShifted}}, true},
    // 25 Icelandic
    {"is", "Icelandic",
     {{U"°1234567890ö-", U"qwertyuiopð'", U"asdfghjklæ´+", U"<zxcvbnm,.þ"}},
     {{U"¨!\"#$%&/()=Ö_", U"QWERTYUIOPÐ?", U"ASDFGHJKLÆ´*", U">ZXCVBNM;:Þ"}}, true},
    // 26 Türkçe F
    {"tr-f", "Türkçe F",
     {{U"+1234567890/-", U"fgğıodrnhpqw", U"uieaütkmlyşx", U"<jövcçzsb.,"}},
     {{U"*!\"^$%&'()=?_", U"FGĞIODRNHPQW", U"UİEAÜTKMLYŞX", U">JÖVCÇZSB:;"}}},
    // 27 Türkçe Q: dotted and dotless I.
    {"tr-q", "Türkçe Q",
     {{U"\"1234567890*-", U"qwertyuıopğü", U"asdfghjklşi,", U"<zxcvbnmöç."}},
     {{U"é!'^+%&/()=?_", U"QWERTYUIOPĞÜ", U"ASDFGHJKLŞİ;", U">ZXCVBNMÖÇ:"}}},
    // 28 Hebrew: the glyphs a Hebrew system layout types. Letters have no case, so shifted keeps the letter.
    {"he", "Hebrew",
     {{U";1234567890-=", U"/'קראטוןםפ][\\", U"שדגכעיחלךף,", U"זסבהנמצתץ."}},
     {{U"~!@#$%^&*)(_+", U"/'קראטוןםפ}{|", U"שדגכעיחלך:\"", U"זסבהנמצ><?"}}},
    // 29 Dvorak
    {"dvorak", "Dvorak",
     {{U"`1234567890[]", U"',.pyfgcrl/=\\", U"aoeuidhtns-", U";qjkxbmwvz"}},
     {{U"~!@#$%^&*(){}", U"\"<>PYFGCRL?+|", U"AOEUIDHTNS_", U":QJKXBMWVZ"}}},
    // 30 Colemak
    {"colemak", "Colemak",
     {{usBase.rows[0], U"qwfpgjluy;[]\\", U"arstdhneio'", U"zxcvbkm,./"}},
     {{usShifted.rows[0], U"QWFPGJLUY:{}|", U"ARSTDHNEIO\"", U"ZXCVBKM<>?"}}},
}};

// Layouts drawn correctly but not yet offered, because their lessons are not ready:
//  - QWERTZ (de, de-ch, fr-ch, hr) swaps Y and Z, so the word and sentence drills, translated by position, turn
//    English into non-words ("you" becomes "zou").
//  - Dvorak, Colemak and Türkçe F move most letters, and Hebrew moves all of them: the same problem everywhere, and the
//    word drills must be regenerated from the glyphs learned so far.
//  - AZERTY (fr) and Türkçe Q need hand-written overrides for chapters 7 to 9 and 11 to 13 (AZERTY) and 3 and 9 (Türkçe Q).
// See sections 10 and 11 of docs/Keyboard Layouts and Lesson Changes.md.
constexpr std::array kHeldBack{std::string_view("fr"),     std::string_view("de"),     std::string_view("de-ch"),
                               std::string_view("fr-ch"),  std::string_view("hr"),     std::string_view("tr-f"),
                               std::string_view("tr-q"),   std::string_view("he"),     std::string_view("dvorak"),
                               std::string_view("colemak")};

}  // namespace

bool layoutLessonsReady(std::string_view id) {
    return std::find(kHeldBack.begin(), kHeldBack.end(), id) == kHeldBack.end();
}

const std::array<GlyphLayout, 29> &glyphLayouts() { return kLayouts; }

}  // namespace typing::application
