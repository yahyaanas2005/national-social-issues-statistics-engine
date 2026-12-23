// gen_data.cpp - writes data/pakistan_districts_synthetic.csv.
// District names and approximate centroid coordinates are real; the INDICATOR VALUES ARE SYNTHETIC
// (pseudo-random, province-level tendencies only). They are NOT official statistics.
// Replace the CSV with a real PBS / World Bank extract in the same column layout to use real data.
#include <cstdio>
#include "../include/dsa/util.hpp"
using namespace dsa;

struct D { const char* name; int prov; double lat, lon; };
static const char* PROV[] = {"Punjab", "Sindh", "Khyber Pakhtunkhwa", "Balochistan", "Islamabad"};
static const char* PFX[] = {"PB", "SD", "KP", "BL", "IS"};
static const D DS[] = {
 {"Lahore",0,31.55,74.34},{"Faisalabad",0,31.42,73.08},{"Rawalpindi",0,33.60,73.05},{"Multan",0,30.20,71.47},
 {"Gujranwala",0,32.16,74.19},{"Sialkot",0,32.49,74.53},{"Bahawalpur",0,29.40,71.68},{"Sargodha",0,32.08,72.67},
 {"Sahiwal",0,30.67,73.11},{"Rahim Yar Khan",0,28.42,70.30},{"Dera Ghazi Khan",0,30.05,70.64},{"Jhang",0,31.27,72.32},
 {"Gujrat",0,32.57,74.08},{"Sheikhupura",0,31.71,73.98},{"Kasur",0,31.12,74.45},{"Okara",0,30.81,73.45},
 {"Mianwali",0,32.58,71.54},{"Layyah",0,30.96,70.94},{"Muzaffargarh",0,30.07,71.19},{"Attock",0,33.77,72.36},
 {"Jhelum",0,32.93,73.73},{"Chakwal",0,32.93,72.86},{"Bhakkar",0,31.63,71.07},{"Khanewal",0,30.30,71.93},
 {"Karachi",1,24.86,67.01},{"Hyderabad",1,25.39,68.37},{"Sukkur",1,27.70,68.86},{"Larkana",1,27.56,68.21},
 {"Mirpur Khas",1,25.53,69.01},{"Nawabshah",1,26.25,68.41},{"Thatta",1,24.75,67.92},{"Badin",1,24.66,68.84},
 {"Tharparkar",1,24.74,69.80},{"Jacobabad",1,28.28,68.44},{"Khairpur",1,27.53,68.76},{"Dadu",1,26.73,67.78},
 {"Umerkot",1,25.36,69.74},{"Ghotki",1,28.00,69.32},
 {"Peshawar",2,34.01,71.52},{"Mardan",2,34.20,72.04},{"Abbottabad",2,34.15,73.21},{"Swat",2,34.75,72.36},
 {"Kohat",2,33.59,71.44},{"Bannu",2,32.99,70.60},{"Dera Ismail Khan",2,31.83,70.90},{"Mansehra",2,34.33,73.20},
 {"Charsadda",2,34.15,71.74},{"Nowshera",2,34.01,71.98},{"Lakki Marwat",2,32.61,70.91},{"Chitral",2,35.85,71.79},
 {"Quetta",3,30.18,66.99},{"Gwadar",3,25.12,62.33},{"Kech",3,26.00,63.05},{"Khuzdar",3,27.80,66.62},
 {"Sibi",3,29.55,67.88},{"Zhob",3,31.34,69.45},{"Loralai",3,30.37,68.60},{"Nasirabad",3,28.55,68.22},
 {"Kalat",3,29.02,66.59},{"Panjgur",3,26.97,64.10},
 {"Islamabad",4,33.68,73.05}
};
// base values per province: poverty, unemployment, literacy, healthcare, inflation, crime ; then spread
static const double BASE[5][6] = {{18,6.0,66,62,11.0,40},{26,6.5,58,55,11.5,48},{28,7.0,55,52,12.0,38},{42,8.0,42,38,12.5,42},{8,5.0,88,85,10.5,35}};
static const double SPR[6] = {7, 2.0, 9, 10, 1.5, 11};
static const double LO[6] = {1, 1, 15, 10, 5, 5}, HI[6] = {80, 25, 98, 98, 25, 95};

int main(int argc, char** argv) {
    const char* path = argc > 1 ? argv[1] : "data/pakistan_districts_synthetic.csv";
    FILE* f = std::fopen(path, "w");
    if (!f) { std::perror("open"); return 1; }
    std::fprintf(f, "# SYNTHETIC DEMONSTRATION DATA - NOT OFFICIAL STATISTICS.\n");
    std::fprintf(f, "# District names and centroids are approximate; indicator values are pseudo-random (seed 2026).\n");
    std::fprintf(f, "# Replace with a real PBS / World Bank extract using the same 12 columns.\n");
    std::fprintf(f, "code,name,province,year,poverty,unemployment,literacy,healthcare,inflation,crime,lat,lon\n");
    Rng rng(2026);
    int cnt[5] = {0, 0, 0, 0, 0};
    for (const D& d : DS) {
        double v[6];
        for (int j = 0; j < 6; ++j) {
            v[j] = BASE[d.prov][j] + SPR[j] * rng.gauss() * 0.6;
            if (v[j] < LO[j]) v[j] = LO[j];
            if (v[j] > HI[j]) v[j] = HI[j];
        }
        std::fprintf(f, "%s-%02d,%s,%s,2024,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.2f,%.2f\n", PFX[d.prov], ++cnt[d.prov],
                     d.name, PROV[d.prov], v[0], v[1], v[2], v[3], v[4], v[5], d.lat, d.lon);
    }
    std::fclose(f);
    std::printf("wrote %s\n", path);
    return 0;
}
