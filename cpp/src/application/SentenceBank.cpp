#include "application/SentenceGenerator.h"

// The built-in sentence frames. Each is written so every combination of its choices reads as a real sentence: where a
// verb only fits some nouns, the pair is one option ("{Bees hummed|Birds sang}"), never two independent choices. "a"
// is never written before a choice that could start with a vowel. Level 1 frames are short and plain (no digits, no
// quotes, no semicolons); level 2 adds length and commas; level 3 adds numbers, quotes, brackets and semicolons.

namespace typing::application {

const std::vector<SentenceFrame> &builtInSentenceFrames() {
    static const std::vector<SentenceFrame> frames{
        // Everyday
        {"everyday", 1, "{@name} {made|poured|brewed} a {hot|warm|fresh|big} cup of {tea|coffee|cocoa} {*time}."},
        {"everyday", 1,
         "The {kettle clicked|radio hummed|phone buzzed|clock ticked|fridge hummed} "
         "{softly|once|again|quietly} in the {kitchen|hall|dark|corner} {*time}."},
        {"everyday", 1,
         "We {took|carried|moved|dragged} the {bags|boxes|books|plants} {to the car|up the stairs|into the "
         "hall|out to the porch} {before dinner|after school|at noon|in the rain}."},
        {"everyday", 1,
         "{@name} {found|lost|dropped} {a key|a glove|a coin|a pen|a ticket} {by the door|on the bus|under the "
         "bed|near the gate}."},
        {"everyday", 1,
         "For {@name}, it was a {quiet|busy|slow|long|bright} {day|week|morning|evening} at "
         "{home|work|school|the shop}."},
        {"everyday", 1,
         "The {cat|dog|puppy|kitten|old dog} {slept|napped|waited|sat} by the {fire|door|window|stairs} {all "
         "day|until noon|for hours}."},
        {"everyday", 2,
         "After {breakfast|lunch|dinner}, {@name} {tidied|cleaned|sorted out} the {kitchen|garage|attic|spare room} "
         "and opened a window to let in {fresh air|the breeze|some sunlight}."},
        {"everyday", 2,
         "{@friend} {called|texted|wrote} to ask whether {@name} could {borrow|return|bring back} the {ladder|blue "
         "umbrella|old bicycle|camping stove} on {*weekday}."},
        {"everyday", 2,
         "The {neighbours|children|students|twins} {painted|built|repaired|sanded} {a bench|a fence|the shed door|a "
         "bird box} {together|over the weekend|in one afternoon|without any help}."},
        {"everyday", 2,
         "When {@name} got home {*time}, someone had left a {note|parcel|basket of apples|bunch of flowers|jar "
         "of honey} on the {step|doormat|front porch}, but nobody knew who."},
        {"everyday", 3,
         "{@name}'s list for {*weekday} read: {milk|eggs|bread|rice}, {soap|batteries|stamps|light bulbs}, and "
         "{#2-9} {oranges|lemons|tins of beans|apples}."},
        {"everyday", 3,
         "\"Are you {coming|ready|nearly done}?\" {@friend} {asked|called|shouted} from the "
         "{hallway|garden|car|stairs}; {@name} {replied|answered|called back}, \"{Two minutes|Just a second|Almost}!\""},
        {"everyday", 3,
         "The bus was {#3-15} minutes late (again), so {@name} {walked|jogged|cycled} the last {#2-4} stops instead."},
        {"everyday", 3,
         "On {*weekday} the {shop|bakery|library|post office} opens at {#7-9}:{#1-5}0 and closes at {#5-7}:{#0-3}0 "
         "sharp."},

        // Nature
        {"nature", 1,
         "{Small|Soft|Grey|Cold|Gentle} waves {washed|rolled|lapped} over the {stones|sand|rocks|shells} {at "
         "dawn|all night|by the pier|near the cliffs}."},
        {"nature", 1,
         "A {fox|deer|hare|heron|badger} {crossed|watched|left|circled} the {field|path|stream|meadow} {at "
         "dusk|in the mist|without a sound}."},
        {"nature", 1,
         "The {old|tall|bare|young} {oak|pine|birch|willow} {swayed|creaked|bent|shook} in the "
         "{wind|storm|breeze} {all night|at dawn|for hours|again}."},
        {"nature", 1,
         "In {@name}'s garden, {bees hummed|birds sang|moths drifted|crickets chirped} {around the roses|along "
         "the hedge|over the grass|near the pond} {all afternoon|until dark|at sunset}."},
        {"nature", 1,
         "Rain {fell|tapped|drummed|pattered} on the {roof|leaves|tent|window|shed} {for hours|all night|until "
         "dawn|all weekend} while {@name} {slept|read|cooked|waited}."},
        {"nature", 1,
         "The {sky|hill|lake|field|river} turned {gold|pink|grey|silver|orange} as the sun {set|rose|went "
         "down} over {@town}."},
        {"nature", 2,
         "By {late|early} {autumn|spring|summer}, the {river|lake|valley|forest} {looked|seemed|felt} "
         "{wider|quieter|greener|wilder} than it had in years."},
        {"nature", 2,
         "{Fresh|Light|Steady} rain left {bright|cool|round} drops on the {leaves|ferns|petals|moss}, and the "
         "{garden|forest|valley} smelled of {earth|pine|wet stone}."},
        {"nature", 2,
         "High on the {ridge|hill|cliff}, a {hawk|kestrel|buzzard|falcon} {circled|hovered|drifted} "
         "{slowly|patiently|silently} above the {fields|valley|woods|heather}."},
        {"nature", 2,
         "The {first|last} {snow|frost} of the {year|season} {covered|dusted|whitened} the "
         "{hills|lawn|path|rooftops} {overnight|by morning|before anyone woke}."},
        {"nature", 3,
         "In {*month}, the {meadow|marsh|orchard} is home to {#20-90} kinds of {wildflowers|insects|birds}; "
         "{some|several|a few} are {rare|hard to spot|found nowhere else}."},
        {"nature", 3,
         "The tide {turned|rose|fell} at {#1-11}:{#1-5}5 {a.m.|p.m.}, and by then the {seals|gulls|crabs} had "
         "{vanished|moved on|gone quiet}."},
        {"nature", 3,
         "\"Look up!\" {@name} {whispered|said|called}; {#3-9} {swans|geese|cranes|herons} were "
         "{flying|gliding|heading} {south|north|west|east} in a {neat|loose|long} line."},
        {"nature", 3,
         "{@name} {read|learned|was surprised to hear} that lichen grows {slowly|steadily} - often less than "
         "{#2-5} mm a year - yet it {covers|softens|colours} {whole walls|old stones|fallen trees}."},

        // Technology
        {"technology", 1,
         "{@name} {saved|backed up|copied|renamed} the {file|folder|photo|draft} {before lunch|at once|again|by "
         "mistake}."},
        {"technology", 1,
         "{@name}'s {laptop|printer|router|screen} {froze|restarted|flickered|beeped} {twice|again|without "
         "warning|during the call}."},
        {"technology", 1,
         "A {short|small|quick|simple} {fix|patch|change} {solved|ended|cleared up} the {bug|problem|issue|crash} "
         "{in minutes|for good|that day}."},
        {"technology", 1,
         "Before the trip to {@town}, we {charged|updated|tested|packed} {all the|both|our} "
         "{phones|tablets|cameras|laptops}."},
        {"technology", 1,
         "Clear {names|notes|comments|labels|titles} make {code|files|programs|folders} "
         "{easy|easier|simpler|quicker} to {read|follow|search}."},
        {"technology", 1,
         "The {lights|fans|screens|speakers|printers} in the {office|lab|studio|library} "
         "{hummed|glowed|clicked|buzzed} all {day|night|week}."},
        {"technology", 2,
         "Before the {meeting|demo|launch|deadline}, {@name} {checked|tested|reviewed} every {link|button|form|page} "
         "on the {website|app|dashboard} {twice|carefully|one more time}."},
        {"technology", 2,
         "The {new|shared|spare|borrowed} {server|computer|drive|keyboard} {was|felt|seemed} "
         "{faster|quieter|slower|louder} {than expected|than before|than last year}."},
        {"technology", 2,
         "{@friend} {wrote|sketched|drafted} a {small|simple|tiny} {script|tool|program} that {sorts|renames|tidies} "
         "{photos|files|notes|emails} {by date|by name|in seconds}."},
        {"technology", 2,
         "{@friend}'s advice: if the {screen|app|program|page|game} {freezes|stops responding|goes blank|slows "
         "down}, {save your work|wait a moment|close a few tabs|restart it} and try again."},
        {"technology", 3,
         "The {update|download|backup|upload} reached {#10-99}% after {#2-9} minutes; {@name} "
         "{sighed|smiled|waited}, then {made tea|stretched|checked the news}."},
        {"technology", 3,
         "{@name} {always|often|usually} presses {Ctrl+S to save the work|Ctrl+Z to undo a mistake|Ctrl+C to "
         "copy the text|Ctrl+F to find a word} - it takes {one|a single} {keystroke|second|tap}."},
        {"technology", 3,
         "Error {#100-599} (\"{file not found|access denied|disk full|timed out}\") appeared at {#1-12}:{#1-5}{#0-9} "
         "{a.m.|p.m.}; the {fix|cause} took {#2-40} minutes to find."},
        {"technology", 3,
         "Version {#2-9}.{#0-9}.{#0-9} adds {dark mode|offline maps|faster search|voice notes}, fixes {#3-30} bugs, "
         "and {uses|needs} {less memory|less power|less space}."},

        // Travel
        {"travel", 1, "{@name} {packed|carried|took} a {small|light|red|blue} bag for the {trip|train|ferry|flight}."},
        {"travel", 1,
         "The {train|bus|ferry|tram} to {@town} {left|came|was} {on time|late|early} {today|again|as usual}."},
        {"travel", 1,
         "{@name} and {@friend} {walked|wandered|cycled|drove} {along the coast|through the old town|over the "
         "hills|past the harbour} {at sunset|all day|for hours}."},
        {"travel", 1,
         "A {kind|friendly|tired|cheerful} {guide|driver|porter|clerk} {pointed|waved|showed} us to the "
         "{gate|platform|exit|square|ferry}."},
        {"travel", 1,
         "The {map|sign|guide|app} {said|showed that} the {museum|castle|market|beach|station} in {@town} was "
         "{close|near|far|uphill}."},
        {"travel", 1,
         "Our {room|tent|cabin|hut} in {@town} had a {view|path|track} down to the {sea|lake|river|bay}."},
        {"travel", 2,
         "From the {window|deck|balcony|hilltop}, {@name} could see {fishing boats|red rooftops|church towers|olive "
         "groves} {stretching|scattered|spread out} {to the horizon|across the valley|along the bay}."},
        {"travel", 2,
         "{@friend} {booked|found|chose} a {quiet|cosy|tiny|bright} room above a {bakery|bookshop|cafe|flower shop} "
         "in {@town}."},
        {"travel", 2,
         "The {night|slow|last|early} train to {@town} {wound|rattled|crawled} through {tunnels|forests|vineyards|snowy "
         "valleys} {for hours|all the way|without a stop}."},
        {"travel", 2,
         "Every {street|corner|alley|square} in the {old|little|busy} {town|port|quarter} {had|hid|held} a "
         "{fountain|cafe|small shrine|bench in the shade}."},
        {"travel", 3,
         "Flight {AB|CK|LM|TR}{#100-999} to {@town} leaves from gate {#1-40}{A|B|C} at {#1-11}:{#1-5}5; boarding "
         "closes {#15-30} minutes earlier."},
        {"travel", 3,
         "{@name}'s {notebook|journal|diary} listed {#3-9} {cities|towns|islands}, {#2-6} {ferries|night trains|border "
         "crossings} and one rule: \"{Never skip|Always try} the {local|morning|street} {bread|coffee|market}.\""},
        {"travel", 3,
         "The road {climbed|twisted|narrowed} for {#5-40} km (with {#3-20} hairpin bends); at the top, the air was "
         "{thin|cold|still} and {clear|sharp|quiet}."},
        {"travel", 3,
         "\"Is this seat {free|taken}?\" {@friend} asked; the {old man|young woman|traveller|student} "
         "{nodded|smiled|shrugged} and moved {a coat|a bag|some books} out of the way."},

        // Food
        {"food", 1, "{@name} {baked|cut|wrapped|shared} a {warm|fresh|small|round} loaf of bread."},
        {"food", 1,
         "{@friend} says the {soup|stew|sauce|rice} {needs|could use} {more salt|a little pepper|fresh herbs|a "
         "squeeze of lemon}."},
        {"food", 1,
         "{@name} and I {picked|washed|sliced|ate} {ripe plums|red apples|green beans|sweet pears} {from the "
         "garden|at the market|after dinner}."},
        {"food", 1,
         "A {big|small|heavy|black} pot of {water|soup|beans|rice} {bubbled|simmered|steamed} on the "
         "{stove|fire} {all morning|for hours|until dinner}."},
        {"food", 1,
         "{Mum|Dad|Gran|Grandpa|Uncle Joe} {made|served|cooked} {pancakes|pasta|soup|curry|stew} for "
         "{lunch|dinner|everyone}."},
        {"food", 2,
         "{Lunch|Dinner|Breakfast|Supper} at {@name}'s was {simple|quick|late|early} that day: {bread and "
         "cheese|rice and beans|soup and toast|eggs and greens}."},
        {"food", 2,
         "{@friend} {stirred|tasted|seasoned} the {curry|risotto|chowder|stew} {slowly|carefully|twice}, then added a "
         "{pinch|spoonful|dash} of {cumin|parsley|chilli|thyme}."},
        {"food", 2,
         "The {market|bakery|stall|cafe} on the {corner|square|harbour} in {@town} sells {spiced buns|warm "
         "pretzels|honey cakes|fresh figs} {every morning|on weekends|until noon}."},
        {"food", 2,
         "{Roast|Grill|Fry|Bake} the {peppers|onions|mushrooms|tomatoes|courgettes} until they {soften|turn "
         "golden|start to char}, and keep the heat {low|steady|gentle|medium}."},
        {"food", 2,
         "Nothing beats {fresh|warm|homemade|hot} {bread|soup|pie|pasta|stew} on a {cold|wet|grey|long} "
         "{evening|afternoon|day}."},
        {"food", 3,
         "Mix {#2-4} cups of flour, {#2-3} eggs and {#100-300} ml of milk; rest the batter for {#10-30} minutes (no "
         "longer)."},
        {"food", 3,
         "\"Who {ate|took|finished} the last {slice|piece|biscuit|bite}?\" {@name} {asked|demanded|wondered}; "
         "{@friend} {looked away|kept quiet|grinned|coughed}."},
        {"food", 3,
         "The {recipe|card|label} says: bake at {#160-220} degrees for {#20-55} minutes, then let it cool for {#5-15} "
         "minutes."},
        {"food", 3,
         "By {#9-11}:{#0-5}0 the cafe had sold {#20-80} {croissants|muffins|scones}, {#10-40} {pies|tarts|loaves} - "
         "and all of the {lemon|apple|carrot|ginger} cake."},

        // Science
        {"science", 1,
         "The {moon|sun|evening star} {rose|set|glowed|shone} {low|bright|pale|red} over the "
         "{hills|sea|city|fields|harbour}."},
        {"science", 1,
         "{@name} learned that {plants|trees|ferns|seedlings} need {light|water|warmth|good soil} to "
         "{grow|live|thrive}."},
        {"science", 1,
         "{@name} {showed|explained|noticed} that {sound travels|light moves|heat spreads} {quickly|in "
         "waves|in all directions} {through the air|across the room|from its source}."},
        {"science", 1,
         "{@name} and I {looked|peered|gazed} at the {stars|moon|comet|planets} through a "
         "{small|borrowed|new|big} telescope."},
        {"science", 1,
         "{@name} {showed|reminded|told} us that {a magnet pulls on iron|a prism splits light|a compass points "
         "north|a lens bends light} {every time|without fail|in any weather}."},
        {"science", 2,
         "{@name} {measured|recorded|logged} the {temperature|rainfall|wind speed|air pressure} {every hour|each "
         "morning|twice a day} for a {week|month|season}."},
        {"science", 2,
         "In the {lab|classroom|garage|kitchen|shed}, the {students|team|twins|class} {grew salt "
         "crystals|tested paper rockets|compared bean plants|mixed coloured solutions} {over a week|step by "
         "step|with great care}."},
        {"science", 2,
         "Astronomers expect the {comet|asteroid} to {pass|fly|sweep} {close to|near|past} Earth next "
         "{*month}, but it poses no danger."},
        {"science", 2,
         "Every {experiment|study|project} needs a {clear|simple|careful} {question|plan|method}, a fair "
         "{test|comparison|control} and {honest|careful|patient} notes."},
        {"science", 3,
         "{@name} {read|learned|heard} {in class|on the radio|in a book} that water freezes at 0 degrees "
         "Celsius and boils at 100 (at sea level); adding {salt|sugar} raises the boiling point {slightly|a "
         "little}."},
        {"science", 3,
         "{@friend} told {@name}: \"Sunlight takes about 8 minutes to reach Earth; from {the Moon, light takes "
         "just over 1 second|Mars at its closest, it takes about 3 minutes|Jupiter, it takes 33 to 54 "
         "minutes}.\""},
        {"science", 3,
         "The {sample|culture|mixture} was kept at {#20-40} degrees for {#2-48} hours; {#3-12} out of {#13-20} "
         "{trials|tests|runs} showed the same {result|change|pattern}."},
        {"science", 3,
         "\"Why is the sky blue?\" {@name} asked. {@friend} {explained|said|answered}: \"Air scatters blue light more "
         "than red, so it reaches us from every direction.\""},
        {"science", 3,
         "\"Why do we see lightning before we hear thunder?\" {@friend} asked; \"light travels nearly a million times "
         "faster than sound,\" {@name} {said|replied|explained}."},

        // Sport
        {"sport", 1,
         "{@name} {ran three laps|swam ten lengths|cycled two loops|walked four miles} before "
         "{work|school|breakfast}."},
        {"sport", 1, "The {ball|puck|shot} {hit|struck|clipped} the {post|bar|net} and {bounced|spun|rolled} {away|out|wide}."},
        {"sport", 1,
         "Our {team|club|side|crew} {won|lost|drew} the {match|game|final} {at home|away|in the rain} on "
         "{*weekday}."},
        {"sport", 1,
         "A {fast|slow|long|steady|short} {run|swim|ride|climb|walk} {clears|calms|lifts} the "
         "{mind|mood|head}."},
        {"sport", 1,
         "{@name} {says|thinks|knows} you should {stretch|warm up|breathe slowly|drink water} before "
         "{every|each} {game|race|run|session}."},
        {"sport", 1,
         "The {crowd|fans|players|coaches} in {@town} {cheered|clapped|sang|shouted} {as the whistle blew|at "
         "full time|after the goal}."},
        {"sport", 2,
         "{@friend} {served|passed|kicked|threw} the ball {low|high|hard|wide}, and the {crowd|bench|coach|keeper} "
         "{gasped|cheered|groaned|froze}."},
        {"sport", 2,
         "Training {starts|begins} {early|at dawn|before school|after work|at noon} on {*weekday}, {rain or "
         "shine|whatever the weather|even in winter}."},
        {"sport", 2,
         "The {marathon|relay|bike race|charity walk} {wound|ran|passed} through the {old town|park|harbour|valley}, "
         "and {thousands|hundreds|crowds} {lined|filled|packed} the {streets|route|roadside}."},
        {"sport", 2,
         "{@name} {tied|laced|checked} {both shoes|the laces|the boots} {twice|tightly|carefully}, took a deep breath, "
         "and stepped onto the {track|court|field|pitch}."},
        {"sport", 3,
         "With {#2-9} minutes left, the score was {#1-4}-{#0-3}; the {keeper|captain|striker} "
         "{shouted|signalled|called}, \"{Hold the line|Push forward|Stay calm|Keep going}!\""},
        {"sport", 3,
         "{@name}'s best times: {#11-15}.{#10-99} s (100 m), {#50-59}.{#10-99} s (400 m) and {#4-5}:{#10-59} (1,500 "
         "m)."},
        {"sport", 3,
         "The {climbers|cyclists|rowers|runners} set off at {#5-7}:{#0-5}0 a.m.; by noon they had covered {#12-48} km "
         "- more than {half|two thirds} of the {route|course}."},
        {"sport", 3,
         "\"Again!\" the coach {called|said|shouted}; the {team|squad|class} {groaned|laughed|nodded} but did {#3-8} "
         "more {laps|sprints|lengths|drills}."},
    };
    return frames;
}

const WordLists &builtInWordLists() {
    static const WordLists lists{
        {"name", {"Maya", "Leo", "Sam", "Priya", "Omar", "Lena", "Kai", "Nora", "Ravi", "Ines", "Tom",
                  "Aisha", "Jonas", "Mei", "Felix", "Zara", "Hugo", "Asha", "Ben", "Yuki", "Elena", "Theo"}},
        {"friend", {"Alex", "Rosa", "Dev", "Nina", "Luca", "Amara", "Jin", "Clara", "Malik", "Eva", "Noah",
                    "Sofia", "Arjun", "Ivy", "Max", "Tara"}},
        {"town", {"Ashford", "Brookvale", "Millbrook", "Larkhill", "Westport", "Elmstead", "Stonebridge", "Fairhaven",
                  "Oakmere", "Redcliff"}},
        {"time", {"this morning", "at dawn", "after lunch", "by evening", "late at night", "on Sunday", "before noon",
                  "at sunset", "last week", "after work"}},
        {"weekday", {"Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"}},
        {"month", {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October",
                   "November", "December"}},
    };
    return lists;
}

}  // namespace typing::application
