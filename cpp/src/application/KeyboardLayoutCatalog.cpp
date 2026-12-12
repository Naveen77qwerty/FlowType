#include "KeyboardLayoutCatalog.h"

#include <algorithm>

namespace typing::application {
namespace {

// Glyph source. The 30 letter-block positions of every layout (Q..P, A..;, Z../) are the live capture in Appendix A of
// docs/Keyboard Layouts and Lesson Changes.md; KeyboardLayoutCatalogTest keeps them equal to it. Türkçe F and AZERTY
// follow the site's drawing, read from the raw page text in A.5 (where the doc says the pairing of shifted and base
// labels is its own reading): AZERTY here is the Belgian-style board the site draws, with ! on the 8 key and = at the
// slash position. Shifted glyphs, the ISO extra keys and the rows the doc does not list are from the standard layouts;
// the site draws only the shift and base labels. Español (America Latina) prints Ç at the slash position and Hebrew
// prints / there, as the live capture says, although a real Latin American keyboard has - and a real Hebrew one has a
// full stop on those keys.

constexpr GlyphRows usBase{{U"`1234567890-=", U"qwertyuiop[]\\", U"asdfghjkl;'", U"zxcvbnm,./"}};
constexpr GlyphRows usShifted{{U"~!@#$%^&*()_+", U"QWERTYUIOP{}|", U"ASDFGHJKL:\"", U"ZXCVBNM<>?"}};

// Bottom row shared by the Nordic and most other ISO layouts: an extra < > key, then Z..M , . -
constexpr std::u32string_view isoBottom = U"<zxcvbnm,.-";
constexpr std::u32string_view isoBottomShifted = U">ZXCVBNM;:_";
constexpr std::u32string_view qwertzBottom = U"<yxcvbnm,.-";
constexpr std::u32string_view qwertzBottomShifted = U">YXCVBNM;:_";

const std::array<GlyphLayout, 35> kLayouts{{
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
     {{U"|1234567890'¿", U"qwertyuiop´+", U"asdfghjklñ{}", U"<zxcvbnm,.ç"}},
     {{U"°!\"#$%&/()=?¡", U"QWERTYUIOP¨*", U"ASDFGHJKLÑ[]", U">ZXCVBNM;:Ç"}}, true},
    // 7 Español (ISO)
    {"es", "Español (ISO)",
     {{U"º1234567890'¡", U"qwertyuiop`+", U"asdfghjklñ´ç", isoBottom}},
     {{U"ª!\"·$%&/()=?¿", U"QWERTYUIOP^*", U"ASDFGHJKLÑ¨Ç", isoBottomShifted}}, true},
    // 8 Français (AZERTY): digits need Shift; comma, semicolon, colon and ! are on the bottom row.
    {"fr", "Français (AZERTY)",
     {{U"²&é\"'(§è!çà)-", U"azertyuiop^$", U"qsdfghjklmù`", U"<wxcvbn,;:="}},
     {{U"²1234567890°_", U"AZERTYUIOP¨*", U"QSDFGHJKLM%£", U">WXCVBN?./+"}}, true},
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
     {{U"§1234567890xq", U"fgğıodrnhp;>", U"uieaütkmlyş=", U"wjövcçzsb.,"}},
     {{U"±!*\"'(/)-%:XQ", U"FGĞIODRNHP$<", U"UİEAÜTKMLYŞ+", U"WJÖVCÇZSB?-"}}},
    // 27 Türkçe Q: dotted and dotless I.
    {"tr-q", "Türkçe Q",
     {{U"\"1234567890*-", U"qwertyuıopğü", U"asdfghjklşi,", U"<zxcvbnmöç."}},
     {{U"é!'^+%&/()=?_", U"QWERTYUIOPĞÜ", U"ASDFGHJKLŞİ;", U">ZXCVBNMÖÇ:"}}},
    // 28 Hebrew: the glyphs a Hebrew system layout types. Letters have no case, so shifted keeps the letter.
    {"he", "Hebrew",
     {{U";1234567890-=", U"/'קראטוןםפ][\\", U"שדגכעיחלךף,", U"זסבהנמצתץ/"}},
     {{U"~!@#$%^&*)(_+", U"/'קראטוןםפ}{|", U"שדגכעיחלך:\"", U"זסבהנמצ><?"}}},
    // 29 Dvorak
    {"dvorak", "Dvorak",
     {{U"`1234567890[]", U"',.pyfgcrl/=\\", U"aoeuidhtns-", U";qjkxbmwvz"}},
     {{U"~!@#$%^&*(){}", U"\"<>PYFGCRL?+|", U"AOEUIDHTNS_", U":QJKXBMWVZ"}}},
    // 30 Colemak
    {"colemak", "Colemak",
     {{usBase.rows[0], U"qwfpgjluy;[]\\", U"arstdhneio'", U"zxcvbkm,./"}},
     {{usShifted.rows[0], U"QWFPGJLUY:{}|", U"ARSTDHNEIO\"", U"ZXCVBKM<>?"}}},

    // Popular layouts the Typing.com dropdown does not have. All are Latin-script, so Practice works on them, and none
    // moves a letter off the standard positions except the QWERTZ swap of Y and Z. Not live-verified like the 30
    // above: the letter positions are the standard layouts, and the punctuation and extra keys are from memory.
    // 31 United States International: the US grid; ' " ` ~ ^ are dead keys, and accented letters use AltGr.
    {"us-intl", "United States International", usBase, usShifted, true},
    // 32 Irish: the same board as British (PC); accented vowels use AltGr.
    {"ie", "Irish",
     {{U"`1234567890-=", U"qwertyuiop[]", U"asdfghjkl;'#", U"\\zxcvbnm,./"}},
     {{U"¬!\"£$%^&*()_+", U"QWERTYUIOP{}", U"ASDFGHJKL:@~", U"|ZXCVBNM<>?"}}, true},
    // 33 Polish (Programmers): the US grid; the Polish letters use AltGr.
    {"pl", "Polish (Programmers)", usBase, usShifted, true},
    // 34 Czech (QWERTZ): digits need Shift; the right-pinky slot is ů.
    {"cs", "Czech (QWERTZ)",
     {{U";+ěščřžýáíé=´", U"qwertzuiopú)", U"asdfghjklů§¨", qwertzBottom}},
     {{U"°1234567890%ˇ", U"QWERTZUIOP/(", U"ASDFGHJKL\"!'", U">YXCVBNM?:_"}}, true},
    // 35 Slovak (QWERTZ): digits need Shift; the right-pinky slot is ô.
    {"sk", "Slovak (QWERTZ)",
     {{U";+ľščťžýáíé=´", U"qwertzuiopúä", U"asdfghjklô§ň", qwertzBottom}},
     {{U"°1234567890%ˇ", U"QWERTZUIOP/(", U"ASDFGHJKL\"!)", U">YXCVBNM?:_"}}, true},
    // 36 Hungarian (QWERTZ): the digits sit on the number row as ö ü ó follow 9; the right-pinky slot is é.
    {"hu", "Hungarian (QWERTZ)",
     {{U"0123456789öüó", U"qwertzuiopőú", U"asdfghjkléáű", U"íyxcvbnm,.-"}},
     {{U"§'\"+!%/=()ÖÜÓ", U"QWERTZUIOPŐÚ", U"ASDFGHJKLÉÁŰ", U"ÍYXCVBNM?:_"}}, true},
}};

// Layouts drawn correctly but not yet offered, because their lessons are not ready:
//  - Dvorak, Colemak, Türkçe F and Türkçe Q put letters on the keys that US has for punctuation (and the other way
//    round), so the commas and full stops of the sentence drills, typed by position, turn into letters. Their word
//    drills also need a word list that is built from the glyphs learned so far.
//  - Hebrew moves every letter, and needs right-to-left typing and drills.
//  - AZERTY (fr) needs hand-written overrides for chapters 7 to 9 and 11 to 13 (the comma and period are on other keys).
// Layouts that only swap a few letters (QWERTZ) are offered: words in the drills keep their spelling, and a word whose
// letters are not all on taught keys yet is swapped for one that is (see LessonLocalizer).
// See sections 10 and 11 of docs/Keyboard Layouts and Lesson Changes.md.
constexpr std::array kHeldBack{std::string_view("fr"),     std::string_view("tr-f"), std::string_view("tr-q"),
                               std::string_view("he"),     std::string_view("dvorak"), std::string_view("colemak")};

}  // namespace

bool layoutLessonsReady(std::string_view id) {
    return std::find(kHeldBack.begin(), kHeldBack.end(), id) == kHeldBack.end();
}

const std::array<GlyphLayout, 35> &glyphLayouts() { return kLayouts; }

}  // namespace typing::application
