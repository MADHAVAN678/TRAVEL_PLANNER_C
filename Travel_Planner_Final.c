/* ======================================================================
 *  TRAVEL PLANNER & TOURISM MANAGEMENT SYSTEM
 *  First-year C project (menu driven)
 *
 *  Concepts used: variables, conditions, loops, functions, recursion,
 *  1D/2D arrays, strings, pointers, dynamic memory (malloc/calloc),
 *  structures, unions, pointers to structures, text and binary files.
 *
 *  Files created at run time (in the folder where you run the program):
 *     user.txt       (text)   - registered name and mobile number
 *     travellers.txt (text)   - saved number of travellers
 *     trips.dat      (binary) - saved trips (array of struct Trip)
 *
 *  Compile:  gcc travel_planner.c -o travel_planner
 *  Run    :  ./travel_planner      (Windows: travel_planner.exe)
 * ====================================================================== */

#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

/* ----------------------------- constants ----------------------------- */
#define USER_FILE        "user.txt"
#define TRAVELLER_FILE   "travellers.txt"
#define TRIP_FILE        "trips.dat"

#define NAME_LEN         50
#define MOBILE_LEN       11
#define TEXT_LEN         96
#define MAX_SEL          9      /* maximum places in one city            */
#define MAX_TRAVELLERS   50
#define MAX_DAYS         60

#define NUM_COUNTRIES    9
#define NUM_STATES       6
#define NUM_CITIES       10
#define NUM_PACKAGES     4
#define NUM_TRANSPORT    5

/* ---------------------------- structures ----------------------------- */
struct User {                       /* registered user                    */
    char name[NAME_LEN];
    char mobile[MOBILE_LEN];
};

struct Entry {                      /* one item in a selection list       */
    const char *name;
    int supported;                  /* 1 = fully working, 0 = coming soon */
};

struct Place {                      /* one tourist place                  */
    int city;                       /* index of the city it belongs to    */
    const char *name;
    const char *location;
    const char *description;
    const char *features;
    const char *history;
    const char *info;
    int fee;                        /* approx. entry fee per person (Rs.) */
};

struct Package {                    /* travel package                     */
    const char *name;
    const char *stay;
    const char *transport;
    const char *food;
    const char *sightseeing;
    const char *extras;
    int minPrice, maxPrice;         /* per person per day (Rs.)           */
    int roomPerNight;               /* per room, 2 persons per room       */
    int foodPerDay;                 /* per person                         */
    int localPerDay;                /* local transport per vehicle (4 pax)*/
    int guidePerDay;                /* guide charge per day for the group */
    int otherPerDay;                /* misc. cost per person per day      */
};

union Rate {                        /* a transport mode is charged either */
    int perPersonTenths;            /* per person per km (in 1/10 Rs.)    */
    int perVehicle;                 /* or per vehicle per km (Rs.)        */
};

struct Transport {
    const char *name;
    int isVehicle;                  /* 1 = per vehicle, 0 = per person    */
    union Rate rate;
    int minFare;                    /* minimum one-way fare per person    */
};

struct Location {                   /* result of a location selection     */
    int city;
    char label[TEXT_LEN];
};

struct Trip {                       /* one planned trip (saved in binary) */
    char start[TEXT_LEN];
    char dest[TEXT_LEN];
    int startCity, destCity;
    int nplaces;
    char places[MAX_SEL][64];       /* 2D array of selected place names   */
    int fees[MAX_SEL];
    int travellers;
    int days;
    int transport;                  /* index in transports[]              */
    int package;                    /* index in packages[], -1 = none     */
    double budget;                  /* 0 = not calculated yet             */
};

struct Budget {                     /* result of the budget calculation   */
    int km;
    long transport, stay, food, local, sight, other, total, perPerson;
};

/* ------------------------------ tables ------------------------------- */
static const struct Entry countries[NUM_COUNTRIES] = {
    {"India", 1}, {"Japan", 0}, {"France", 0}, {"Switzerland", 0},
    {"Italy", 0}, {"United States", 0}, {"Australia", 0},
    {"United Kingdom", 0}, {"Other Countries", 0}
};

static const struct Entry indiaStates[NUM_STATES] = {
    {"Tamil Nadu", 1}, {"Kerala", 0}, {"Karnataka", 0},
    {"Maharashtra", 0}, {"Delhi", 0}, {"Other States", 0}
};

static const struct Entry cities[NUM_CITIES] = {
    {"Chennai", 1}, {"Madurai", 1}, {"Coimbatore", 1}, {"Ooty", 1},
    {"Kanyakumari", 1}, {"Tiruchirappalli", 1}, {"Thanjavur", 1},
    {"Rameswaram", 1}, {"Salem", 1}, {"Tirunelveli", 1}
};

/* approximate road distance in km between the cities above */
static const int distKm[NUM_CITIES][NUM_CITIES] = {
    {  0, 460, 505, 560, 710, 330, 350, 560, 340, 620},
    {460,   0, 215, 310, 245, 135, 160, 170, 235, 155},
    {505, 215,   0,  85, 440, 215, 260, 380, 165, 370},
    {560, 310,  85,   0, 520, 300, 345, 460, 245, 455},
    {710, 245, 440, 520,   0, 380, 400, 330, 480,  85},
    {330, 135, 215, 300, 380,   0,  60, 290, 140, 290},
    {350, 160, 260, 345, 400,  60,   0, 260, 200, 310},
    {560, 170, 380, 460, 330, 290, 260,   0, 400, 230},
    {340, 235, 165, 245, 480, 140, 200, 400,   0, 380},
    {620, 155, 370, 455,  85, 290, 310, 230, 380,   0}
};

/* Places are grouped city by city (city index is the first field). */
static const struct Place placeDb[] = {
    /* ---- 0 Chennai ---- */
    {0, "Marina Beach", "Kamarajar Salai, Chennai",
     "One of the longest natural urban beaches in the world, about 13 km along the Bay of Bengal.",
     "Sunrise views, evening promenade, kite flying, snack stalls and memorials of Tamil leaders.",
     "Developed in the 1880s during British rule; a favourite public space of the city ever since.",
     "Best in early morning or evening. Swimming is unsafe because of strong currents.", 0},
    {0, "Kapaleeshwarar Temple", "Mylapore, Chennai",
     "Famous Dravidian-style temple of Lord Shiva with a tall, colourful gopuram.",
     "Sculpture-rich gopuram, large temple tank and grand festivals such as Panguni Peruvizha.",
     "The present structure dates to about the 16th century (Vijayanagara period).",
     "Dress modestly. Open early morning to night with an afternoon break.", 0},
    {0, "Fort St. George", "Rajaji Salai, Fort area, Chennai",
     "First English fortress in India; now houses government offices and a museum.",
     "Fort Museum with colonial artefacts, St. Mary's Church and a very tall flagstaff.",
     "Built between 1639 and 1644 by the East India Company; Chennai grew around it.",
     "Only the museum is open to visitors. Carry a photo ID. Fee is approximate.", 25},
    {0, "Government Museum", "Pantheon Road, Egmore, Chennai",
     "One of the oldest museums in India, with many galleries in one complex.",
     "Famous Bronze Gallery of Chola sculptures, archaeology, natural history and children's museum.",
     "Established in 1851; preserves the art and heritage of South India.",
     "Allow 2-3 hours. Closed on Fridays. Fee is approximate.", 50},
    {0, "San Thome Basilica", "Santhome, Mylapore, Chennai",
     "A beautiful neo-Gothic Catholic church close to the coast.",
     "Tall white spires, stained glass windows and a small museum.",
     "Believed to stand over the tomb of St. Thomas the Apostle; present church completed in 1893.",
     "Maintain silence inside the church. Best visited in the morning.", 0},

    /* ---- 1 Madurai ---- */
    {1, "Meenakshi Amman Temple", "Madurai Old City",
     "Historic temple of Goddess Meenakshi and Lord Sundareswarar, the heart of Madurai.",
     "14 gateway towers, Hall of Thousand Pillars, Golden Lotus tank and rich sculptures.",
     "Madurai was a Tamil Sangam-era capital; the temple was largely rebuilt by Nayak rulers in the 17th century.",
     "Mobile phones are restricted inside. Open early morning to night with an afternoon break.", 0},
    {1, "Thirumalai Nayakkar Mahal", "Near Meenakshi Temple, Madurai",
     "A grand palace in Indo-Saracenic style built by King Thirumalai Nayak.",
     "Huge pillars, a spacious courtyard, ornate arches and an evening sound-and-light show.",
     "Built around 1636; only a part of the original palace survives today.",
     "Fee is approximate. Show timings vary, so check before visiting.", 50},
    {1, "Gandhi Memorial Museum", "Tamukkam, Madurai",
     "A museum on the life and struggle of Mahatma Gandhi.",
     "Gandhi's belongings, photographs and a gallery on India's freedom movement.",
     "Housed in the 17th-century palace of Rani Mangammal.",
     "Free entry. Check timings before visiting.", 0},
    {1, "Vandiyur Mariamman Teppakulam", "Vandiyur, Madurai",
     "One of the largest temple tanks in India with a central shrine.",
     "Central mandapam, lit up with lamps during the Teppam float festival.",
     "Built by King Thirumalai Nayak in 1645.",
     "Float festival is held in January-February. Beautiful at sunset.", 0},
    {1, "Azhagar Kovil", "About 21 km north of Madurai",
     "Temple of Lord Kallazhagar (Vishnu) at the foot of the Alagar hills.",
     "Forested hill setting, stone carvings and the famous Chithirai festival.",
     "Praised in ancient Tamil Vaishnava hymns; one of the 108 Divya Desams.",
     "Best visited in the morning. Local buses and taxis are available.", 0},
    {1, "Pazhamudircholai", "Alagar hills, north of Madurai",
     "Hill shrine of Lord Murugan, one of his six sacred abodes.",
     "Natural spring (Nupura Gangai), dense forest and cool air.",
     "Mentioned in classical Tamil literature as a Murugan shrine.",
     "Carry water. Roads are narrow, so plan a cab or two-wheeler.", 0},
    {1, "Samanar Hills", "Keezhakuilkudi village, near Madurai",
     "A rocky hill with ancient Jain remains.",
     "Stone beds, rock carvings of Jain Tirthankaras and old Tamil Brahmi inscriptions.",
     "Jain monks lived here over 2,000 years ago.",
     "Wear good shoes. Visit in the morning to avoid heat.", 0},
    {1, "Koodal Azhagar Temple", "Central Madurai",
     "Ancient Vishnu temple close to the city centre.",
     "Unique three-tier tower with Vishnu in sitting, standing and reclining poses.",
     "One of the 108 Divya Desam temples of Vaishnavism.",
     "Easy to combine with Meenakshi Amman Temple in one day.", 0},
    {1, "Tirupparankundram Murugan Temple", "About 8 km southwest of Madurai",
     "Rock-cut cave temple of Lord Murugan.",
     "Carved cave sanctum, sacred pond and a hilltop dargah and mosque nearby.",
     "First of the six sacred abodes of Murugan, linked with his wedding to Deivanai.",
     "Located near the railway line. Very crowded during festivals.", 0},

    /* ---- 2 Coimbatore ---- */
    {2, "Marudhamalai Murugan Temple", "Marudhamalai, near Coimbatore",
     "Popular hill temple of Lord Murugan on the Western Ghats foothills.",
     "Hilltop views, steps and a road to the top, peaceful forest surroundings.",
     "A centuries-old temple important in Kongu region devotion.",
     "Go early in the morning for cool weather.", 0},
    {2, "Isha Yoga Center and Adiyogi", "Velliangiri foothills, west of Coimbatore",
     "A yoga and meditation centre with a huge Shiva statue.",
     "112-foot Adiyogi bust, Dhyanalinga and a green mountain backdrop.",
     "The centre was established in the 1990s.",
     "Dress modestly. Check visiting rules and timings in advance.", 0},
    {2, "Siruvani Waterfalls", "About 37 km west of Coimbatore",
     "Scenic waterfall and dam area in the Western Ghats.",
     "Forest drive, cool streams and wildlife sightings.",
     "The Siruvani water is famous for its sweet taste.",
     "Entry is controlled by the Forest Department, so confirm permission first.", 30},
    {2, "VOC Park and Zoo", "Gandhipuram area, Coimbatore",
     "City park with a small zoo and play area.",
     "Animals, gardens, toy train and a children's play area.",
     "Named after freedom fighter V. O. Chidambaram Pillai.",
     "Good for families. Zoo is usually closed one day a week.", 20},
    {2, "Perur Pateeswarar Temple", "Perur, west of Coimbatore",
     "Ancient Shiva temple on the bank of the Noyyal river.",
     "Intricately carved pillars, a fine sabha mandapam and a large tank.",
     "Traced to the Chola period with later Nayak additions.",
     "Dress modestly. Best visited in the morning.", 0},

    /* ---- 3 Ooty ---- */
    {3, "Government Botanical Garden", "Udhagamandalam (Ooty)",
     "A large terraced garden with rare trees and flowers.",
     "Lawns, a fossil tree trunk, fern house and a flower show in summer.",
     "Laid out in 1848 during British rule.",
     "Fee is approximate. Go in the morning for cool weather.", 50},
    {3, "Ooty Lake", "Udhagamandalam (Ooty)",
     "A man-made lake surrounded by eucalyptus trees.",
     "Boating, pedal boats and a children's play area.",
     "Created in 1824 by John Sullivan, the Collector of Coimbatore.",
     "Boating charges are extra. Crowded in summer.", 0},
    {3, "Doddabetta Peak", "About 9 km from Ooty",
     "The highest peak in the Nilgiri hills at 2,637 metres.",
     "Telescope house, misty viewpoints and forest walks.",
     "A landmark of the Nilgiri Biosphere Reserve.",
     "Clouds cover the view by afternoon, so go early.", 10},
    {3, "Nilgiri Mountain Railway", "Ooty railway station",
     "A heritage toy train climbing the Nilgiri hills.",
     "Rack-and-pinion track, tunnels, bridges and valley views.",
     "UNESCO World Heritage Site; opened in stages from 1899 to 1908.",
     "Fare is approximate. Book tickets in advance.", 300},
    {3, "Government Rose Garden", "Vijayanagaram, Ooty",
     "Terraced garden with thousands of rose plants.",
     "Many colours of roses, arches and viewpoints over Ooty town.",
     "Started in 1995 to mark 100 years of the Ooty flower show.",
     "Best between April and June. Fee is approximate.", 30},

    /* ---- 4 Kanyakumari ---- */
    {4, "Vivekananda Rock Memorial", "Rock island off Kanyakumari",
     "A memorial built on a rock island in the sea.",
     "Meditation hall, ferry ride and Sri Pada Mandapam.",
     "Swami Vivekananda meditated here in 1892; memorial completed in 1970.",
     "Ferry ticket (fee shown) also covers the Thiruvalluvar Statue visit. Queues are long.", 50},
    {4, "Thiruvalluvar Statue", "Island next to the Vivekananda Rock",
     "A 133-feet statue of the Tamil poet-saint Thiruvalluvar.",
     "133 feet height for the 133 chapters of the Thirukkural.",
     "Unveiled on 1 January 2000.",
     "Reached by the same ferry; no separate fee added here.", 0},
    {4, "Kumari Amman Temple", "Kanyakumari seashore",
     "Temple of Goddess Kanya Kumari facing the sea.",
     "Famous nose-ring diamond and sea-facing sanctum.",
     "A sacred Shakti shrine, mentioned in ancient literature.",
     "Men may be asked to remove shirts inside. Go early.", 0},
    {4, "Gandhi Memorial Mandapam", "Kanyakumari",
     "Memorial where Gandhi's ashes were kept for public viewing.",
     "Designed so the sun lights the memorial spot on 2 October.",
     "Built after 1948 in memory of Mahatma Gandhi.",
     "Free entry. Good sunset point nearby.", 0},
    {4, "Padmanabhapuram Palace", "Thuckalay, about 35 km from Kanyakumari",
     "A beautiful wooden palace of the former Travancore rulers.",
     "Carved teak ceilings, murals, old throne room and a clock tower.",
     "One of the finest examples of traditional Kerala-style wooden architecture.",
     "Closed on Mondays. Fee is approximate.", 50},

    /* ---- 5 Tiruchirappalli ---- */
    {5, "Rockfort Temple", "Tiruchirappalli city",
     "A temple complex on a huge ancient rock.",
     "Over 400 steps, Ucchi Pillayar shrine at the top and fine views of the city.",
     "Pallava, Nayak and other rulers contributed to the rock-cut shrines.",
     "Start early and wear comfortable shoes. Fee is approximate.", 10},
    {5, "Sri Ranganathaswamy Temple", "Srirangam island, Tiruchirappalli",
     "One of the largest functioning Hindu temples in the world.",
     "21 gopurams, seven walls and a towering Rajagopuram.",
     "A major Divya Desam of Vaishnavism with Chola, Pandya and Nayak contributions.",
     "Expect large crowds on festival days. Open throughout the day.", 0},
    {5, "Jambukeswarar Temple", "Thiruvanaikaval, Tiruchirappalli",
     "A Shiva temple dedicated to the water element.",
     "A sanctum where water always flows around the Shiva lingam.",
     "One of the five Pancha Bhoota Sthalams; linked with early Chola king Kocengannan.",
     "Dress modestly. Visit in the morning.", 0},
    {5, "Kallanai (Grand Anicut)", "About 15 km from Tiruchirappalli",
     "An ancient dam across the Kaveri river.",
     "Stone masonry structure, river views and a small park.",
     "Built by Karikala Chola about 2,000 years ago; still in use.",
     "Best after monsoon when the river is full.", 0},
    {5, "Our Lady of Lourdes Church", "Tiruchirappalli city",
     "A Gothic-style church inspired by the Lourdes basilica in France.",
     "Tall spires, stained glass and a peaceful garden.",
     "Built in the 19th century by Jesuit missionaries.",
     "Maintain silence inside. Open during the day.", 0},

    /* ---- 6 Thanjavur ---- */
    {6, "Brihadisvara Temple", "Thanjavur city",
     "A magnificent Chola temple of Lord Shiva, also called the Big Temple.",
     "A 66-metre vimana, giant Nandi statue and a huge granite capstone.",
     "Built by Raja Raja Chola I and completed in 1010 CE; UNESCO World Heritage Site.",
     "Visit in the morning or evening for the best light.", 0},
    {6, "Thanjavur Maratha Palace", "East Main Street, Thanjavur",
     "A royal palace complex of Nayak and Maratha rulers.",
     "Durbar Hall, tall tower, art gallery with Chola bronzes and old palace courtyards.",
     "Built by Nayaks in the 16th century; later used by the Marathas.",
     "Fee is approximate and includes the museum.", 50},
    {6, "Saraswathi Mahal Library", "Inside the Palace complex, Thanjavur",
     "One of the oldest libraries in Asia.",
     "Thousands of palm-leaf manuscripts in many languages.",
     "Developed by Serfoji II in the early 19th century.",
     "Entry is usually covered by the palace ticket.", 0},
    {6, "Schwartz Church", "Near Sivaganga Park, Thanjavur",
     "A historic church from the 18th century.",
     "Simple architecture and a marble memorial of Serfoji II.",
     "Built in 1779 for the missionary C. F. Schwartz.",
     "Peaceful stop; combine with the Palace visit.", 0},

    /* ---- 7 Rameswaram ---- */
    {7, "Ramanathaswamy Temple", "Rameswaram island",
     "A holy temple of Lord Shiva and a Char Dham pilgrimage site.",
     "Very long pillared corridors and 22 holy wells (theerthams).",
     "Associated with the Ramayana; expanded by Pandya and Sethupathi rulers.",
     "Take the sacred bath in the theerthams before the darshan if you wish.", 0},
    {7, "Pamban Bridge", "Pamban, connecting Rameswaram to the mainland",
     "A famous sea bridge between the island and the mainland.",
     "Sea views on both sides and trains crossing the water.",
     "The historic rail bridge opened in 1914; a new vertical-lift rail bridge now exists too.",
     "Best at sunrise and sunset. Take care on the road bridge.", 0},
    {7, "Dhanushkodi", "Eastern tip of Rameswaram island",
     "A ghost town at the meeting point of the Bay of Bengal and Indian Ocean.",
     "White sand, ruined church and railway station, view towards Adam's Bridge.",
     "Destroyed by a cyclone in 1964.",
     "Travel by shared jeep or van. Visit before sunset.", 0},
    {7, "Dr. A. P. J. Abdul Kalam Memorial", "Pei Karumbu, Rameswaram",
     "Memorial of India's former President and scientist.",
     "Museum, replicas of missiles and rockets and photos from his life.",
     "Kalam was born in Rameswaram in 1931; the memorial opened in 2017.",
     "Open most days. Check timings before visiting.", 0},
    {7, "Agni Theertham", "Near Ramanathaswamy Temple",
     "A sacred seashore where pilgrims take a holy dip.",
     "Calm sea, rituals and a busy shoreline.",
     "Believed to be the place Lord Rama bathed.",
     "Take care of belongings. Early morning is best.", 0},

    /* ---- 8 Salem ---- */
    {8, "Yercaud", "Shevaroy Hills, about 30 km from Salem",
     "A cool hill station known as the Jewel of the South.",
     "Yercaud Lake, coffee estates, viewpoints such as Lady's Seat.",
     "Developed as a hill retreat during British times.",
     "Roads have sharp curves. Weather is cool all year.", 0},
    {8, "Mettur Dam", "Mettur, about 50 km from Salem",
     "A big dam across the Kaveri river.",
     "Dam park, huge reservoir and sunset views.",
     "Completed in 1934; one of the oldest large dams in India.",
     "A park is open in the evenings.", 0},
    {8, "Kiliyur Falls", "Yercaud hills, Salem district",
     "A high waterfall in the Shevaroy hills.",
     "Forest path to the viewpoint and cool mist during rain.",
     "A popular natural attraction of the region.",
     "Visit after rains. Take care on wet rocks.", 0},
    {8, "Sugavaneswarar Temple", "Salem city",
     "An old Shiva temple in the centre of the city.",
     "Stone sculptures and a large temple tank.",
     "A centuries-old temple of the region.",
     "Dress modestly. Open morning and evening.", 0},

    /* ---- 9 Tirunelveli ---- */
    {9, "Nellaiappar Temple", "Tirunelveli town",
     "A large Shiva temple of the Pandya period.",
     "Musical pillars, long corridors and a huge complex.",
     "Expanded by Nayak rulers in later centuries.",
     "Dress modestly. Open morning and evening.", 0},
    {9, "Courtallam Waterfalls", "Kutralam, about 60 km from Tirunelveli",
     "A group of waterfalls known as the Spa of South India.",
     "Main Falls, Five Falls and herbal-water baths.",
     "A popular retreat for centuries.",
     "Best season is June to September. Watch weather alerts.", 0},
    {9, "Kalakkad Mundanthurai Tiger Reserve", "Western Ghats, near Tirunelveli",
     "A protected forest reserve with rich wildlife.",
     "Tigers, elephants, lion-tailed macaques and forest streams.",
     "Declared a tiger reserve to protect Western Ghats wildlife.",
     "Permission and safari slots must be booked. Fee is approximate.", 100},
    {9, "Panchalankurichi Fort", "Panchalankurichi, about 40 km from Tirunelveli",
     "A memorial fort of the freedom fighter Veerapandiya Kattabomman.",
     "Replica fort, small museum and statues.",
     "Kattabomman fought the British here in the late 18th century.",
     "Combine with a trip to nearby towns.", 10}
};
#define PLACE_TOTAL ((int)(sizeof placeDb / sizeof placeDb[0]))

static const struct Package packages[NUM_PACKAGES] = {
    {"Premium Package",
     "5-star luxury hotel, deluxe room",
     "Private chauffeur-driven premium car, airport/station pick-up and drop",
     "All meals at fine-dining restaurants",
     "Private guided tours with an expert guide and priority entry",
     "Travel insurance, spa access, welcome gift, 24x7 concierge",
     9000, 15000, 12000, 2500, 2500, 3000, 1000},
    {"Platinum Package",
     "4-star hotel, deluxe room",
     "Private AC car for local travel, pick-up and drop",
     "Breakfast, lunch and dinner at good restaurants",
     "Guided tours with an English/local guide",
     "Travel insurance, free Wi-Fi, 24x7 helpline",
     5000, 8000, 6500, 1500, 1800, 2000, 600},
    {"Gold Package",
     "3-star hotel, standard AC room",
     "Shared AC vehicle for sightseeing",
     "Breakfast and dinner included",
     "Group guided sightseeing",
     "Free Wi-Fi, basic helpline",
     2500, 4000, 3000, 800, 1000, 1000, 300},
    {"Silver Package",
     "Budget hotel or lodge, basic room",
     "Local buses and auto-rickshaws (self-arranged)",
     "Breakfast only",
     "Self-guided sightseeing (no guide)",
     "Basic trip support by phone",
     1000, 2000, 1200, 400, 500, 0, 150}
};

static const struct Transport transports[NUM_TRANSPORT] = {
    {"Bus",            0, {15},                 100},
    {"Train",          0, {10},                  80},
    {"Car",            1, {11},     0},
    {"Flight",         0, {70},                2500},
    {"Rental Vehicle", 1, {18},     0}
};

/* ------------------------- global program state ---------------------- */
static struct User user;            /* saved registration                 */
static int registered = 0;
static int travellers = 0;          /* 0 = not entered yet (Option 7)     */
static struct Trip current;         /* trip being planned                 */
static int planned = 0;             /* 1 once Plan My Trip is completed   */
static int currentRecord = -1;      /* record number in trips.dat or -1   */

/* ==================================================================== */
/*                          INPUT HELPERS                               */
/* ==================================================================== */

/* Read one line safely (no scanf problems); exits cleanly on end of input */
static void read_line(const char *prompt, char *buf, size_t size)
{
    printf("%s", prompt);
    fflush(stdout);
    if (fgets(buf, (int)size, stdin) == NULL) {
        printf("\n\nInput ended. Closing Travel Planner.\n");
        exit(0);
    }
    if (strchr(buf, '\n') == NULL) {          /* line was too long: discard rest */
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) { }
    }
    buf[strcspn(buf, "\r\n")] = '\0';
}

/* Read an integer in [min, max]; keeps asking until the input is valid */
static int read_int(const char *prompt, int min, int max)
{
    char buf[32], *end;
    long v;
    for (;;) {
        read_line(prompt, buf, sizeof buf);
        v = strtol(buf, &end, 10);
        while (isspace((unsigned char)*end)) end++;
        if (end != buf && *end == '\0' && v >= min && v <= max)
            return (int)v;
        printf("  Invalid input. Please enter a number from %d to %d.\n", min, max);
    }
}

/* Remove leading and trailing spaces */
static void trim(char *s)
{
    char *start = s;
    size_t len;
    while (isspace((unsigned char)*start)) start++;
    if (start != s) memmove(s, start, strlen(start) + 1);
    len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) s[--len] = '\0';
}

static int is_valid_name(const char *s)
{
    int letters = 0;
    const char *p;
    for (p = s; *p; p++) {
        if (isalpha((unsigned char)*p)) letters++;
        else if (*p != ' ' && *p != '.') return 0;
    }
    return letters >= 2;
}

static int is_valid_mobile(const char *s)
{
    int i;
    if (strlen(s) != 10) return 0;
    for (i = 0; i < 10; i++)
        if (!isdigit((unsigned char)s[i])) return 0;
    return s[0] >= '6' && s[0] <= '9';
}

/* ==================================================================== */
/*                  FILE HANDLING: USER AND TRAVELLERS                  */
/* ==================================================================== */

static int load_user(struct User *u)
{
    FILE *fp = fopen(USER_FILE, "r");
    char line1[NAME_LEN + 8], line2[40];
    int ok = 0;
    if (fp == NULL) return 0;
    if (fgets(line1, sizeof line1, fp) != NULL && fgets(line2, sizeof line2, fp) != NULL) {
        line1[strcspn(line1, "\r\n")] = '\0';
        line2[strcspn(line2, "\r\n")] = '\0';
        if (is_valid_name(line1) && strlen(line1) < NAME_LEN && is_valid_mobile(line2)) {
            strcpy(u->name, line1);
            strcpy(u->mobile, line2);
            ok = 1;
        }
    }
    fclose(fp);
    return ok;
}

static void save_user(const struct User *u)
{
    FILE *fp = fopen(USER_FILE, "w");
    if (fp == NULL) {
        printf("  Warning: could not save registration details.\n");
        return;
    }
    fprintf(fp, "%s\n%s\n", u->name, u->mobile);
    fclose(fp);
}

static void load_travellers(void)
{
    FILE *fp = fopen(TRAVELLER_FILE, "r");
    int n;
    if (fp == NULL) return;
    if (fscanf(fp, "%d", &n) == 1 && n >= 1 && n <= MAX_TRAVELLERS)
        travellers = n;
    fclose(fp);
}

static void save_travellers(void)
{
    FILE *fp = fopen(TRAVELLER_FILE, "w");
    if (fp == NULL) {
        printf("  Warning: could not save number of travellers.\n");
        return;
    }
    fprintf(fp, "%d\n", travellers);
    fclose(fp);
}

/* ==================================================================== */
/*                 FILE HANDLING: TRIPS (BINARY FILE)                   */
/* ==================================================================== */

/* Save the trip: overwrite its record if already saved, else append. */
static void save_trip(const struct Trip *t)
{
    FILE *fp = NULL;
    if (currentRecord >= 0) {
        fp = fopen(TRIP_FILE, "rb+");
        if (fp != NULL &&
            fseek(fp, (long)currentRecord * (long)sizeof(struct Trip), SEEK_SET) != 0) {
            fclose(fp);
            fp = NULL;
        }
    }
    if (fp == NULL) {                       /* new record: append at the end */
        fp = fopen(TRIP_FILE, "ab");
        if (fp == NULL) {
            printf("  Error: could not open the trip file.\n");
            return;
        }
        fseek(fp, 0, SEEK_END);
        currentRecord = (int)(ftell(fp) / (long)sizeof(struct Trip));
    }
    if (fwrite(t, sizeof *t, 1, fp) == 1) {
        printf("  Trip saved successfully.\n");
    } else {
        printf("  Error: could not write the trip.\n");
        currentRecord = -1;
    }
    fclose(fp);
}

/* Load all saved trips into a malloc'ed array. Caller must free it. */
static struct Trip *load_trips(int *count)
{
    FILE *fp = fopen(TRIP_FILE, "rb");
    struct Trip *list;
    long size;
    int n;
    *count = 0;
    if (fp == NULL) return NULL;
    fseek(fp, 0, SEEK_END);
    size = ftell(fp);
    rewind(fp);
    n = (int)(size / (long)sizeof(struct Trip));
    if (n <= 0) { fclose(fp); return NULL; }
    list = (struct Trip *)malloc((size_t)n * sizeof *list);
    if (list == NULL) { fclose(fp); return NULL; }
    *count = (int)fread(list, sizeof *list, (size_t)n, fp);
    fclose(fp);
    return list;
}

/* Protect against a damaged trip file */
static int trip_is_valid(const struct Trip *t)
{
    int i;

    if (t->nplaces < 0 || t->nplaces > MAX_SEL ||
        t->startCity < 0 || t->startCity >= NUM_CITIES ||
        t->destCity < 0 || t->destCity >= NUM_CITIES ||
        t->days < 1 || t->days > MAX_DAYS ||
        t->travellers < 1 || t->travellers > MAX_TRAVELLERS ||
        t->transport < 0 || t->transport >= NUM_TRANSPORT ||
        t->package < -1 || t->package >= NUM_PACKAGES ||
        t->start[TEXT_LEN - 1] != '\0' || t->dest[TEXT_LEN - 1] != '\0' ||
        !isfinite(t->budget) || t->budget < 0.0)
        return 0;

    for (i = 0; i < t->nplaces; i++) {
        if (t->places[i][sizeof t->places[i] - 1] != '\0' || t->fees[i] < 0)
            return 0;
    }
    return 1;
}

/* ==================================================================== */
/*                           REGISTRATION                               */
/* ==================================================================== */

static void collect_user_details(struct User *u)
{
    char name[NAME_LEN], mob[32];
    for (;;) {
        read_line("Enter full name: ", name, sizeof name);
        trim(name);
        if (is_valid_name(name)) break;
        printf("  Invalid name. Use letters and spaces only (at least 2 letters).\n");
    }
    for (;;) {
        read_line("Enter mobile number (10 digits): ", mob, sizeof mob);
        trim(mob);
        if (is_valid_mobile(mob)) break;
        printf("  Invalid mobile number. Enter 10 digits starting with 6, 7, 8 or 9.\n");
    }
    strcpy(u->name, name);
    strcpy(u->mobile, mob);
}

/* One-time welcome message (uses a malloc'ed upper-case copy of the name) */
static void show_welcome(const char *name)
{
    size_t i, len = strlen(name);
    char *up = (char *)malloc(len + 1);
    if (up != NULL)
        for (i = 0; i <= len; i++) up[i] = (char)toupper((unsigned char)name[i]);
    printf("\nGREETINGS, %s!\n\n", up != NULL ? up : name);
    printf("Welcome to Travel Planner!\n\n");
    printf("We hope to make your journey easier,\n");
    printf("more enjoyable and memorable.\n\n");
    printf("Let us help you plan your perfect trip!\n");
    free(up);
}

/* Returns 1 only when a NEW registration was completed (welcome is shown once) */
static int register_user(void)
{
    int c;
    printf("\n=== REGISTRATION ===\n");
    if (!registered) {
        collect_user_details(&user);
        save_user(&user);
        registered = 1;
        printf("\n  Registration successful.\n");
        return 1;
    }
    printf("  You are already registered.\n");
    printf("  Name   : %s\n  Mobile : %s\n\n", user.name, user.mobile);
    printf("  1. Update details\n");
    printf("  2. Clear registration\n");
    printf("  0. Back to Main Menu\n");
    c = read_int("Enter choice: ", 0, 2);

    if (c == 1) {
        collect_user_details(&user);
        save_user(&user);
        printf("\n  Details updated successfully.\n");
    } else if (c == 2) {
        int confirm = read_int(
            "Clear your saved registration details? (1 = Yes, 0 = No): ", 0, 1);
        if (confirm == 1) {
            if (remove(USER_FILE) == 0) {
                memset(&user, 0, sizeof user);
                registered = 0;
                printf("\n  Registration details cleared successfully.\n");
                printf("  You can register again from the Register option.\n");
            } else {
                printf("\n  Could not clear the registration file.\n");
            }
        } else {
            printf("\n  Registration details were not changed.\n");
        }
    }
    return 0;
}

static void start_screen(void)
{
    int c;
    printf("\n==============================\n");
    printf("     TRAVEL PLANNER SYSTEM\n");
    printf("==============================\n");
    printf("  1. Register\n  2. Continue\n");
    c = read_int("Enter choice: ", 1, 2);
    if (c == 2 && !registered) {
        printf("\n  You have not registered yet. Please register to continue.\n");
        c = 1;
    }
    if (c == 1 && register_user())
        show_welcome(user.name);
}

/* ==================================================================== */
/*                  LOCATION AND PLACE SELECTION                        */
/* ==================================================================== */

/* Show a numbered list; unsupported items are marked and cannot be chosen.
   Returns 0 for Back, otherwise the 1-based number of the chosen item. */
static int pick_entry(const char *title, const struct Entry *list, int n)
{
    int i, c;
    for (;;) {
        printf("\n%s:\n", title);
        for (i = 0; i < n; i++)
            printf("  %d. %s%s\n", i + 1, list[i].name,
                   list[i].supported ? "" : "  (coming soon)");
        printf("  0. Back\n");
        c = read_int("Enter choice: ", 0, n);
        if (c == 0) return 0;
        if (list[c - 1].supported) return c;
        printf("\n  Sorry, %s is not available yet. Please choose another option.\n",
               list[c - 1].name);
    }
}

/* Country -> State. Returns 0 if the user goes back out of the menu. */
static int select_region(const char *heading, const char **country, const char **state)
{
    int c, s;
    printf("\n=== %s ===\n", heading);
    for (;;) {
        c = pick_entry("Select Country", countries, NUM_COUNTRIES);
        if (c == 0) return 0;
        s = pick_entry("Select State", indiaStates, NUM_STATES);
        if (s == 0) continue;               /* back to country list */
        *country = countries[c - 1].name;
        *state = indiaStates[s - 1].name;
        return 1;
    }
}

/* Country -> State -> City. Returns 0 if cancelled. */
static int select_location(const char *heading, struct Location *loc)
{
    const char *country, *state;
    int c;
    for (;;) {
        if (!select_region(heading, &country, &state)) return 0;
        c = pick_entry("Select City", cities, NUM_CITIES);
        if (c != 0) {
            loc->city = c - 1;
            snprintf(loc->label, sizeof loc->label, "%s, %s, %s",
                     cities[c - 1].name, state, country);
            return 1;
        }
    }
}

/* Returns a pointer to the first place of a city and its count */
static const struct Place *get_places(int city, int *count)
{
    int i, first = -1, n = 0;
    for (i = 0; i < PLACE_TOTAL; i++)
        if (placeDb[i].city == city) {
            if (first < 0) first = i;
            n++;
        }
    *count = n;
    return first < 0 ? NULL : &placeDb[first];
}

/* sel == NULL prints a plain list; otherwise a checklist with [X] marks */
static void show_place_list(const struct Place *list, int n, const int *sel)
{
    int i;
    for (i = 0; i < n; i++) {
        if (sel != NULL)
            printf("  [%c] %d. %s\n", sel[i] ? 'X' : ' ', i + 1, list[i].name);
        else
            printf("  %d. %s\n", i + 1, list[i].name);
    }
}

static void show_place_details(const struct Place *p)
{
    printf("\n------------------------------------------------\n");
    printf(" Name        : %s\n", p->name);
    printf(" Location    : %s\n", p->location);
    printf(" Description : %s\n", p->description);
    printf(" Features    : %s\n", p->features);
    printf(" Importance  : %s\n", p->history);
    printf(" Tourist Info: %s\n", p->info);
    if (p->fee > 0) printf(" Entry fee   : approx. Rs. %d per person\n", p->fee);
    else            printf(" Entry fee   : Free or very low\n");
    printf("------------------------------------------------\n");
}

/* ==================================================================== */
/*                         EXPLORE DESTINATIONS                         */
/* ==================================================================== */

static void explore_destinations(void)
{
    const char *country, *state;
    const struct Place *list;
    int c, n, p;
    while (select_region("EXPLORE DESTINATIONS", &country, &state)) {
        for (;;) {
            c = pick_entry("Select City", cities, NUM_CITIES);
            if (c == 0) break;                          /* back to states */
            list = get_places(c - 1, &n);
            for (;;) {
                printf("\nTourist Places in %s:\n", cities[c - 1].name);
                show_place_list(list, n, NULL);
                printf("  0. Back to City List\n");
                p = read_int("Select a place: ", 0, n);
                if (p == 0) break;
                show_place_details(&list[p - 1]);
                printf("\n  0. Back to Tourist Places\n");
                read_int("Enter 0 to go back: ", 0, 0);
            }
        }
    }
}

/* ==================================================================== */
/*                         TRAVEL PACKAGES                              */
/* ==================================================================== */

static void show_package(const struct Package *p)
{
    printf("\n------------------------------------------------\n");
    printf(" %s\n", p->name);
    printf("------------------------------------------------\n");
    printf(" Accommodation : %s\n", p->stay);
    printf(" Transportation: %s\n", p->transport);
    printf(" Food          : %s\n", p->food);
    printf(" Sightseeing   : %s\n", p->sightseeing);
    printf(" Other services: %s\n", p->extras);
    printf(" Price range   : Rs. %d - Rs. %d per person per day\n", p->minPrice, p->maxPrice);
    printf(" (Excludes long-distance travel and entry fees. Prices are approximate.)\n");
}

static void view_packages(void)
{
    int i, c, s;
    for (;;) {
        printf("\n=== TRAVEL PACKAGES (most expensive first) ===\n");
        for (i = 0; i < NUM_PACKAGES; i++)
            printf("  %d. %s\n", i + 1, packages[i].name);
        printf("  5. Back to Main Menu\n");
        c = read_int("Enter choice: ", 1, 5);
        if (c == 5) return;
        show_package(&packages[c - 1]);
        printf("\n  1. Select this package\n  2. Back to packages\n");
        s = read_int("Enter choice: ", 1, 2);
        if (s == 1) {
            current.package = c - 1;
            current.budget = 0;                 /* old estimate is outdated */
            printf("  %s selected for your trip.\n", packages[c - 1].name);
        }
    }
}

/* ==================================================================== */
/*                            TRIP PLANNING                             */
/* ==================================================================== */

static void print_trip(const struct Trip *t, int showBudget)
{
    int i;
    printf("  Starting location : %s\n", t->start);
    printf("  Destination       : %s\n", t->dest);
    printf("  Tourist places    :\n");
    for (i = 0; i < t->nplaces; i++)
        printf("      %d. %s\n", i + 1, t->places[i]);
    printf("  Number of days    : %d\n", t->days);
    printf("  Transportation    : %s\n", transports[t->transport].name);
    if (t->travellers > 0)
        printf("  Travellers        : %d\n", t->travellers);
    if (t->package >= 0) printf("  Package           : %s\n", packages[t->package].name);
    else                 printf("  Package           : Not selected\n");
    if (showBudget) {
        if (t->budget > 0) printf("  Estimated budget  : Rs. %.0f\n", t->budget);
        else               printf("  Estimated budget  : Not calculated yet\n");
    }
}

/* Choose places by toggling; returns 1 when finished, 0 if cancelled. */
static int select_places(const struct Place *list, int n, const char *city, struct Trip *t)
{
    int *sel = (int *)calloc((size_t)n, sizeof(int));      /* dynamic memory */
    int i, c, count, done = 0, result = 0;
    if (sel == NULL) { printf("  Out of memory.\n"); return 0; }

    while (!done) {
        printf("\nTourist Places in %s (select one by one):\n", city);
        show_place_list(list, n, sel);
        printf("\n  10. Back to Destination Selection\n  11. Finish Place Selection\n");
        printf("  12. View Selected Places\n  13. Select ALL Places\n");
        printf("   0. Return directly to Main Menu\n");
        c = read_int("Enter choice: ", 0, 13);

        if (c >= 1 && c <= n) {
            sel[c - 1] = !sel[c - 1];
            printf("  %s %s.\n", list[c - 1].name, sel[c - 1] ? "selected" : "removed");
        } else if (c == 10) {
            done = 1;
            result = -1; /* back to destination selection */
        } else if (c == 13) {
            for (i = 0; i < n; i++) sel[i] = 1;
            printf("  All places selected. Choose 11 to finish.\n");
        } else if (c == 11 || c == 12) {
            for (count = 0, i = 0; i < n; i++) count += sel[i];
            if (count == 0) {
                printf("  No places selected yet. Please select at least one place.\n");
            } else if (c == 12) {
                printf("\n  Selected places:\n");
                for (i = 0; i < n; i++)
                    if (sel[i]) printf("   [X] %s\n", list[i].name);
            } else {
                t->nplaces = 0;
                for (i = 0; i < n; i++)
                    if (sel[i]) {
                        strncpy(t->places[t->nplaces], list[i].name, 63);
                        t->places[t->nplaces][63] = '\0';
                        t->fees[t->nplaces] = list[i].fee;
                        t->nplaces++;
                    }
                result = done = 1;
            }
        } else if (c == 0) {
            done = 1; /* return directly to the main menu */
            result = 0;
        } else {
            printf("  Invalid choice for this city.\n");
        }
    }
    free(sel);
    return result;
}

static void plan_trip(void)
{
    struct Trip t;
    struct Location from, to;
    const struct Place *list;
    int n, i, c;

    printf("\n=== PLAN MY TRIP ===\n");
    if (travellers == 0) {
        printf("  The number of travellers has not been entered yet.\n");
        printf("  Please choose option 2 (Number of Travellers) from the main menu first.\n");
        return;
    }
    memset(&t, 0, sizeof t);

    if (!select_location("A. CURRENT LOCATION", &from)) return;

    /* The place-selection menu can return to this destination step with 10. */
    for (;;) {
        int placeResult;
        if (!select_location("B. DESTINATION", &to)) return;

        list = get_places(to.city, &n);
        printf("\n=== C. SELECT TOURIST PLACES ===");
        placeResult = select_places(list, n, cities[to.city].name, &t);
        if (placeResult == -1) continue; /* 10: back one step */
        if (placeResult == 0) return;    /* 0: main menu */
        break;
    }

    printf("\n=== D. TRIP DURATION ===\n");
    t.days = read_int("Enter number of days (1-60, 0 to cancel): ", 0, MAX_DAYS);
    if (t.days == 0) return;

    printf("\n=== E. TRANSPORTATION ===\n");
    for (i = 0; i < NUM_TRANSPORT; i++)
        printf("  %d. %s\n", i + 1, transports[i].name);
    printf("  0. Cancel\n");
    c = read_int("Enter choice: ", 0, NUM_TRANSPORT);
    if (c == 0) return;

    strcpy(t.start, from.label);
    strcpy(t.dest, to.label);
    t.startCity = from.city;
    t.destCity = to.city;
    t.transport = c - 1;
    t.travellers = travellers;              /* value saved through Option 7 */
    t.package = current.package;            /* keep package chosen earlier  */
    t.budget = 0;
    current = t;
    planned = 1;
    currentRecord = -1;

    printf("\n=== F. TRIP SUMMARY ===\n");
    print_trip(&current, 0);
    if (current.package < 0)
        printf("  (Select a package in option 4 to calculate the budget.)\n");

    printf("\n  1. Save this trip\n  2. Continue without saving\n");
    if (read_int("Enter choice: ", 1, 2) == 1)
        save_trip(&current);
}

/* ==================================================================== */
/*                           TRIP BUDGET                                */
/* ==================================================================== */

/* Recursion: total of the first n entry fees */
static int sum_fees(const int *fees, int n)
{
    if (n <= 0) return 0;
    return fees[n - 1] + sum_fees(fees, n - 1);
}

static void compute_budget(const struct Trip *t, int trav, struct Budget *b)
{
    const struct Package *pk = &packages[t->package];
    const struct Transport *tr = &transports[t->transport];
    int vehicles = (trav + 3) / 4;          /* 4 persons per vehicle */
    int rooms = (trav + 1) / 2;             /* 2 persons per room    */
    int nights = t->days - 1;
    long oneWay;

    b->km = distKm[t->startCity][t->destCity];
    if (b->km == 0) b->km = 30;             /* same city: local trip */

    if (tr->isVehicle) {                    /* union member: per vehicle */
        b->transport = (long)vehicles * tr->rate.perVehicle * b->km * 2;
    } else {                                /* union member: per person  */
        oneWay = (long)b->km * tr->rate.perPersonTenths / 10;
        if (oneWay < tr->minFare) oneWay = tr->minFare;
        b->transport = oneWay * 2 * trav;
    }
    b->stay  = (long)rooms * pk->roomPerNight * nights;
    b->food  = (long)trav * pk->foodPerDay * t->days;
    b->local = (long)vehicles * pk->localPerDay * t->days;
    b->sight = (long)sum_fees(t->fees, t->nplaces) * trav + (long)pk->guidePerDay * t->days;
    b->other = (long)trav * pk->otherPerDay * t->days;
    b->total = b->transport + b->stay + b->food + b->local + b->sight + b->other;
    b->perPerson = (b->total + trav / 2) / trav;
}

static void calculate_budget(void)
{
    struct Budget b;
    int noPlan = !planned, noTrav = (travellers == 0), noPkg = (current.package < 0);

    printf("\n=== TRIP BUDGET ===\n");
    if (noPlan || noTrav || noPkg) {
        printf("  Cannot calculate the budget. Missing details:\n");
        if (noPlan) printf("   - Trip plan (complete option 3, Plan My Trip)\n");
        if (noTrav) printf("   - Number of travellers (option 2)\n");
        if (noPkg)  printf("   - Travel package (select one in option 3)\n");
        return;
    }
    current.travellers = travellers;
    compute_budget(&current, travellers, &b);

    printf("  From         : %s\n  To           : %s\n", current.start, current.dest);
    printf("  Distance     : about %d km each way (%s)\n", b.km, transports[current.transport].name);
    printf("  Travellers   : %d     Days: %d     Package: %s\n",
           travellers, current.days, packages[current.package].name);
    printf("  Places       : %d selected\n\n", current.nplaces);
    printf("  1. Transportation cost (round trip) : Rs. %8ld\n", b.transport);
    printf("  2. Accommodation cost               : Rs. %8ld\n", b.stay);
    printf("  3. Food cost                        : Rs. %8ld\n", b.food);
    printf("  4. Local transportation cost        : Rs. %8ld\n", b.local);
    printf("  5. Sightseeing and entry fees       : Rs. %8ld\n", b.sight);
    printf("  6. Other expenses                   : Rs. %8ld\n", b.other);
    printf("  ------------------------------------------------\n");
    printf("  7. TOTAL TRIP BUDGET                : Rs. %8ld\n", b.total);
    printf("  8. COST PER PERSON                  : Rs. %8ld\n", b.perPerson);
    printf("\n  Note: These are illustrative estimates only. Actual prices may vary.\n");
    printf("  (Assumes round trip, 2 persons per room and 4 persons per vehicle.)\n");

    current.budget = (double)b.total;
    printf("\n  1. Save this trip with the budget\n  2. Back to Main Menu\n");
    if (read_int("Enter choice: ", 1, 2) == 1)
        save_trip(&current);
}

/* ==================================================================== */
/*                            SAVED TRIPS                               */
/* ==================================================================== */

/* Rewrite the saved-trip file without the selected record. */
static int delete_saved_trip(int index, int count)
{
    FILE *fp;
    FILE *tmp;
    struct Trip *list;
    int loaded, i;

    list = load_trips(&loaded);
    if (list == NULL || index < 0 || index >= loaded) {
        free(list);
        return 0;
    }

    tmp = fopen("trips.tmp", "wb");
    if (tmp == NULL) {
        free(list);
        printf("  Error: could not create temporary trip file.\n");
        return 0;
    }

    for (i = 0; i < loaded; i++) {
        if (i != index && fwrite(&list[i], sizeof list[i], 1, tmp) != 1) {
            fclose(tmp);
            remove("trips.tmp");
            free(list);
            printf("  Error: could not rewrite saved trips.\n");
            return 0;
        }
    }
    fclose(tmp);
    free(list);

    /* Close the old file before replacing it (works with Windows C runtimes). */
    fp = fopen(TRIP_FILE, "rb");
    if (fp != NULL) fclose(fp);
    if (remove(TRIP_FILE) != 0 && errno != ENOENT) {
        remove("trips.tmp");
        printf("  Error: could not replace the saved-trip file.\n");
        return 0;
    }
    if (rename("trips.tmp", TRIP_FILE) != 0) {
        printf("  Error: could not install the updated trip file.\n");
        return 0;
    }

    currentRecord = -1;
    (void)count;
    return 1;
}

static void view_saved_trips(void)
{
    struct Trip *list;
    int count, i, c, action;

    printf("\n=== SAVED TRIPS ===\n");
    for (;;) {
        list = load_trips(&count);
        if (list == NULL) {
            count = 0;
            printf("  No saved trips found.\n");
        }

        for (i = 0; i < count; i++) {
            if (trip_is_valid(&list[i]))
                printf("  %d. %s (%d days, Rs. %.0f)\n", i + 1,
                       list[i].dest, list[i].days, list[i].budget);
            else
                printf("  %d. Invalid/old trip record\n", i + 1);
        }
        printf("\n  99. DELETE TRIP HISTORY (clear all saved trips)\n");
        printf("   0. Back to Main Menu\n");
        c = read_int("Select a trip, 99 to delete history, or 0 to go back: ",
                     0, 99);

        if (c == 0) {
            free(list);
            return;
        }

        if (c == 99) {
            free(list);
            action = read_int("Are you sure you want to permanently delete ALL saved trip history?\n  1. Yes, delete history\n  2. No, keep history\nEnter choice: ", 1, 2);
            if (action == 1) {
                if (remove(TRIP_FILE) == 0 || errno == ENOENT) {
                    currentRecord = -1;
                    printf("\n  All saved trip history has been deleted.\n");
                } else {
                    printf("\n  Error: could not delete saved trip history.\n");
                }
            } else {
                printf("  Delete cancelled. Your saved trips are unchanged.\n");
            }
            continue;
        }

        if (c > count) {
            free(list);
            printf("  Invalid choice. Please select a listed trip or 99.\n");
            continue;
        }

        if (trip_is_valid(&list[c - 1])) {
            printf("\n--- Trip %d ---\n", c);
            print_trip(&list[c - 1], 1);
            free(list);
            action = read_int("\n  1. Delete this trip\n  0. Back to saved trips\nEnter choice: ", 0, 1);
            if (action == 1) {
                action = read_int("Are you sure you want to delete this trip? (1. Yes, 2. No): ", 1, 2);
                if (action == 1) {
                    if (delete_saved_trip(c - 1, count))
                        printf("  Trip deleted successfully.\n");
                    else
                        printf("  Trip could not be deleted.\n");
                } else {
                    printf("  Delete operation cancelled.\n");
                }
            }
        } else {
            printf("  This record is from an older/damaged file format. Use 99 to clear old trip history.\n");
            free(list);
        }
    }
}

/* ==================================================================== */
/*                       NUMBER OF TRAVELLERS                           */
/* ==================================================================== */

static void set_travellers(void)
{
    int n;
    printf("\n=== NUMBER OF TRAVELLERS ===\n");
    if (travellers > 0) {
        printf("  Current number of travellers: %d\n", travellers);
        n = read_int("Enter number of travellers (1-50, 0 to keep current): ", 0, MAX_TRAVELLERS);
        if (n == 0) return;
    } else {
        n = read_int("Enter number of travellers (1-50): ", 1, MAX_TRAVELLERS);
    }
    travellers = n;
    save_travellers();
    current.travellers = n;                 /* keep the current plan in step */
    current.budget = 0;                     /* old estimate is outdated      */
    printf("  Number of travellers saved: %d\n", travellers);
}

/* ==================================================================== */
/*                          MAIN MENU AND MAIN                          */
/* ==================================================================== */

static void show_main_menu(void)
{
    printf("\n========== MAIN MENU ==========\n");
    printf("  1. Register\n");
    printf("  2. Number of Travellers\n");
    printf("  3. View Travel Packages\n");
    printf("  4. Plan My Trip\n");
    printf("  5. Calculate Trip Budget\n");
    printf("  6. View Saved Trips\n");
    printf("  7. Explore Destinations\n");
    printf("  8. Exit\n");
}

int main(void)
{
    int choice;

    registered = load_user(&user);
    load_travellers();
    memset(&current, 0, sizeof current);
    current.package = -1;

    start_screen();

    do {
        show_main_menu();
        choice = read_int("Enter your choice: ", 1, 8);
        switch (choice) {
            case 1: if (register_user()) show_welcome(user.name); break;
            case 2: set_travellers();       break;
            case 3: view_packages();        break;
            case 4: plan_trip();            break;
            case 5: calculate_budget();     break;
            case 6: view_saved_trips();     break;
            case 7: explore_destinations(); break;
            default: break;
        }
    } while (choice != 8);

    printf("\nThank you for using Travel Planner!\n\n");
    printf("Have a safe and memorable journey!\n");
    return 0;
}
