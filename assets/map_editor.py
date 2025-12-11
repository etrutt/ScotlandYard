import tkinter as tk
from tkinter import Menu, simpledialog, messagebox
import math
import re
import os

# Check for Pillow
try:
    from PIL import Image, ImageTk, ImageDraw, ImageFont # <--- Added ImageDraw, ImageFont
except ImportError:
    print("CRITICAL ERROR: 'Pillow' library is not installed.")
    print("Please run: pip install Pillow")
    exit(1)

# ================= CONFIGURATION =================
IMAGE_FILE = "CHE_admin_A4.jpg"  # Ensure this file exists
OUTPUT_FILE = "game_board_data.cpp"
PNG_OUTPUT_FILE = "map_export.png" # <--- PNG Filename

# SET THIS TO True FOR SWISS MAP
LOAD_SWISS_MAP = True

# VISUAL SETTINGS
CANVAS_WIDTH = 3500
CANVAS_HEIGHT = 2000
DEFAULT_COLOR = "#000000"

# PHYSICS CONSTANTS
PHYSICS_REPULSION = 200000.0
PHYSICS_SPRING_K = 0.08
PHYSICS_ANCHOR_K = 0.1
PHYSICS_DAMPING = 0.85
PHYSICS_DT = 0.4

COLORS = {
    "taxi": "#FFFFFF", "bus": "#ffcc03", "underground": "#FF0000",
    "s_bahn": "#26348b", "ic": "#df3c2d", "ga": "#000000", "halbtax": "#00CCFF"
}

CPP_ENUM_MAP = {
    "taxi": "TransportType::TAXI", "bus": "TransportType::BUS",
    "underground": "TransportType::UNDERGROUND", "s_bahn": "TransportType::S_BAHN",
    "ic": "TransportType::IC", "ga": "TransportType::GA", "halbtax": "TransportType::HALBTAX"
}

# ================= RAW C++ DATA =================

# 1. SWISS NODE DATA
CPP_SWISS_NODES_DATA = """
       nodes = {
    { ImVec2(1648.0f, 410.0f), 2, false, "Baden" },
    { ImVec2(1959.0f, 330.0f), 3, false, "Winterthur" },
    { ImVec2(2084.0f, 261.0f), 4, false, "Frauenfeld" },
    { ImVec2(1955.0f, 485.0f), 5, false, "Uster" },
    { ImVec2(2143.0f, 411.0f), 6, false, "Wil" },
    { ImVec2(2362.0f, 379.0f), 7, false, "St. Gallen" },
    { ImVec2(2158.0f, 795.0f), 8, false, "Glarus" },
    { ImVec2(2033.0f, 575.0f), 9, false, "Rapperswil-Jona" },
    { ImVec2(1780.0f, 658.0f), 10, false, "Zug" },
    { ImVec2(1862.0f, 966.0f), 11, false, "Altdorf" },
    { ImVec2(2538.0f, 859.0f), 12, false, "Landquart" },
    { ImVec2(2485.0f, 975.0f), 13, false, "Chur" },
    { ImVec2(2395.0f, 1126.0f), 14, false, "Thusis" },
    { ImVec2(2667.0f, 994.0f), 15, false, "Davos" },
    { ImVec2(2656.0f, 1329.0f), 16, false, "St. Moritz" },
    { ImVec2(2293.0f, 993.0f), 17, false, "Flims" },
    { ImVec2(2009.0f, 1113.0f), 18, false, "Disentis" },
    { ImVec2(1846.0f, 1180.0f), 19, false, "Andermatt" },
    { ImVec2(1709.0f, 1014.0f), 20, false, "Engelberg" },
    { ImVec2(1877.0f, 1259.0f), 21, false, "Airolo" },
    { ImVec2(1979.0f, 1341.0f), 22, false, "Faido" },
    { ImVec2(2079.0f, 1436.0f), 23, false, "Biasca" },
    { ImVec2(2133.0f, 1607.0f), 24, false, "Bellinzona" },
    { ImVec2(2002.0f, 1613.0f), 25, false, "Locarno" },
    { ImVec2(2112.0f, 1769.0f), 26, false, "Lugano" },
    { ImVec2(2946.0f, 1041.0f), 27, false, "Scuol" },
    { ImVec2(2310.0f, 473.0f), 28, false, "Herisau" },
    { ImVec2(1880.0f, 121.0f), 29, false, "Schaffhausen" },
    { ImVec2(1516.0f, 445.0f), 30, false, "Aarau" },
    { ImVec2(1371.0f, 488.0f), 31, false, "Olten" },
    { ImVec2(1273.0f, 304.0f), 32, false, "Liestal" },
    { ImVec2(1166.0f, 369.0f), 33, false, "Reinach" },
    { ImVec2(1202.0f, 263.0f), 34, false, "Basel" },
    { ImVec2(1421.0f, 559.0f), 35, false, "Zofingen" },
    { ImVec2(1501.0f, 678.0f), 36, false, "Sursee" },
    { ImVec2(1631.0f, 798.0f), 37, false, "Luzern" },
    { ImVec2(1689.0f, 887.0f), 38, false, "Stans" },
    { ImVec2(1329.0f, 640.0f), 39, false, "Langenthal" },
    { ImVec2(1218.0f, 796.0f), 40, false, "Burgdorf" },
    { ImVec2(1019.0f, 499.0f), 41, false, "Delément" },
    { ImVec2(1083.0f, 884.0f), 43, false, "Bern" },
    { ImVec2(1209.0f, 1074.0f), 44, false, "Thun" },
    { ImVec2(1454.0f, 1062.0f), 45, false, "Brienz" },
    { ImVec2(1352.0f, 1150.0f), 46, false, "Interlaken" },
    { ImVec2(1570.0f, 1107.0f), 47, false, "Meiringen" },
    { ImVec2(893.0f, 1027.0f), 48, false, "Fribourg" },
    { ImVec2(714.0f, 827.0f), 49, false, "Neuchatel" },
    { ImVec2(775.0f, 1009.0f), 50, false, "Payerne" },
    { ImVec2(555.0f, 1270.0f), 51, false, "Lausanne" },
    { ImVec2(749.0f, 1342.0f), 52, false, "Montreux" },
    { ImVec2(211.0f, 1572.0f), 53, false, "Genève" },
    { ImVec2(563.0f, 1023.0f), 54, false, "Yverdon-les-Bains" },
    { ImVec2(888.0f, 411.0f), 55, false, "Porrentury" },
    { ImVec2(1227.0f, 1235.0f), 56, false, "Futigen" },
    { ImVec2(1375.0f, 1232.0f), 57, false, "Lauterbrunnen" },
    { ImVec2(1483.0f, 1192.0f), 58, false, "Grindelwald" },
    { ImVec2(1370.0f, 1511.0f), 59, false, "Visp" },
    { ImVec2(1491.0f, 1438.0f), 60, false, "Brig" },
    { ImVec2(1029.0f, 1577.0f), 61, false, "Sion" },
    { ImVec2(853.0f, 1653.0f), 62, false, "Martigny" },
    { ImVec2(742.0f, 1536.0f), 63, false, "Monthey" },
    { ImVec2(1159.0f, 1320.0f), 64, false, "Adelboden" },
    { ImVec2(1210.0f, 1428.0f), 65, false, "Leukerbad" },
    { ImVec2(719.0f, 1110.0f), 66, false, "Romont" },
    { ImVec2(2563.0f, 1039.0f), 67, false, "Arosa" },
    { ImVec2(2224.0f, 157.0f), 68, false, "Kreuzlingen" },
    { ImVec2(318.0f, 1358.0f), 69, false, "Gland" },
    { ImVec2(497.0f, 1096.0f), 70, false, "Orbe" },
    { ImVec2(1198.0f, 901.0f), 71, false, "Worb" },
    { ImVec2(1489.0f, 869.0f), 72, false, "Entlebuch" },
    { ImVec2(1359.0f, 726.0f), 73, false, "Huttwil" },
    { ImVec2(1615.0f, 950.0f), 74, false, "Sarnen" },
    { ImVec2(1314.0f, 889.0f), 75, false, "Langnau im Emmental" },
    { ImVec2(976.0f, 1102.0f), 76, false, "Plaffeien" },
    { ImVec2(969.0f, 1225.0f), 77, false, "Jaun" },
    { ImVec2(1968.0f, 966.0f), 78, false, "Unterschächen" },
    { ImVec2(2116.0f, 901.0f), 79, false, "Linthal" },
    { ImVec2(2170.0f, 863.0f), 80, false, "Schwanden" },
    { ImVec2(2163.0f, 714.0f), 81, false, "Mollis" },
    { ImVec2(2291.0f, 693.0f), 82, false, "Quarten" },
    { ImVec2(2087.0f, 624.0f), 83, false, "Wangen" },
    { ImVec2(2374.0f, 511.0f), 84, false, "Appenzell" },
    { ImVec2(2161.0f, 559.0f), 85, false, "Wattwil" },
    { ImVec2(2352.0f, 656.0f), 86, false, "Wildhaus" },
    { ImVec2(898.0f, 1458.0f), 87, false, "Les Diablerets" },
    { ImVec2(950.0f, 1334.0f), 88, false, "Saanen" },
    { ImVec2(926.0f, 625.0f), 89, false, "Tavannes" },
    { ImVec2(1057.0f, 575.0f), 90, false, "Moutier" },
    { ImVec2(794.0f, 694.0f), 91, false, "Villeret" },
    { ImVec2(515.0f, 873.0f), 92, false, "Val-de-Travers" },
    { ImVec2(1488.0f, 326.0f), 93, false, "Frick" },
    { ImVec2(1573.0f, 384.0f), 94, false, "Brugg" },
    { ImVec2(1612.0f, 270.0f), 95, false, "Döttingen" },
    { ImVec2(1796.0f, 330.0f), 96, false, "Bülach" },
    { ImVec2(1897.0f, 1531.0f), 97, false, "Maggia" },
    { ImVec2(2152.0f, 1075.0f), 98, false, "Breil" },
    { ImVec2(2336.0f, 1258.0f), 99, false, "Sufers" },
    { ImVec2(2217.0f, 1338.0f), 100, false, "San Bernadino" },
    { ImVec2(2473.0f, 1362.0f), 101, false, "Avers" },
    { ImVec2(2563.0f, 1400.0f), 102, false, "Maloja" },
    { ImVec2(2726.0f, 1240.0f), 103, false, "Zuoz" },
    { ImVec2(2811.0f, 1118.0f), 104, false, "Zernez" },
    { ImVec2(2473.0f, 1107.0f), 105, false, "Lenz" },
    { ImVec2(2522.0f, 1296.0f), 106, false, "Surses" },
    { ImVec2(1959.0f, 686.0f), 107, false, "Einsiedeln" },
    { ImVec2(1940.0f, 879.0f), 108, false, "Muotathal" },
    { ImVec2(1186.0f, 1508.0f), 109, false, "Leuk" },
    { ImVec2(2631.0f, 904.0f), 110, false, "Küblis" },
    { ImVec2(2195.0f, 1179.0f), 111, false, "Lumnezia" },
    { ImVec2(1827.0f, 426.0f), 112, false, "Zürich" },
    { ImVec2(963.0f, 714.0f), 113, false, "Biel" },
    { ImVec2(860.0f, 920.0f), 114, false, "Murten" },
    { ImVec2(1250.0f, 1159.0f), 115, false, "Spiez" },
    { ImVec2(814.0f, 1211.0f), 116, false, "Bulle" },
    { ImVec2(708.0f, 693.0f), 117, false, "La Chaux-de-Fonds" },

"""

# 2. ORIGINAL MAP DATA
CPP_ORIG_NODES_DATA = """
    { ImVec2(143.0f, 45.0f), 1, false },
    { ImVec2(329.0f, 49.0f), 2, false },
    { ImVec2(406.0f, 40.0f), 3, false },
    { ImVec2(504.0f, 44.0f), 4, false },
    { ImVec2(784.0f, 46.0f), 5, false },
    { ImVec2(844.0f, 50.0f), 6, false },
    { ImVec2(941.0f, 52.0f), 7, false },
    { ImVec2(97.0f, 79.0f), 8, false },
    { ImVec2(169.0f, 84.0f), 9, false },
    { ImVec2(350.0f, 97.0f), 10, false },
    { ImVec2(402.0f, 86.0f), 11, false },
    { ImVec2(452.0f, 89.0f), 12, false },
    { ImVec2(539.0f, 93.0f), 13, false },
    { ImVec2(621.0f, 66.0f), 14, false },
    { ImVec2(702.0f, 50.0f), 15, false },
    { ImVec2(795.0f, 96.0f), 16, false },
    { ImVec2(934.0f, 115.0f), 17, false },
    { ImVec2(42.0f, 123.0f), 18, false },
    { ImVec2(132.0f, 120.0f), 19, false },
    { ImVec2(209.0f, 117.0f), 20, false },
    { ImVec2(289.0f, 148.0f), 21, false },
    { ImVec2(408.0f, 143.0f), 22, false },
    { ImVec2(469.0f, 128.0f), 23, false },
    { ImVec2(570.0f, 130.0f), 24, false },
    { ImVec2(636.0f, 111.0f), 25, false },
    { ImVec2(688.0f, 93.0f), 26, false },
    { ImVec2(704.0f, 127.0f), 27, false },
    { ImVec2(750.0f, 114.0f), 28, false },
    { ImVec2(856.0f, 141.0f), 29, false },
    { ImVec2(971.0f, 155.0f), 30, false },
    { ImVec2(86.0f, 168.0f), 31, false },
    { ImVec2(175.0f, 171.0f), 32, false },
    { ImVec2(243.0f, 165.0f), 33, false },
    { ImVec2(368.0f, 163.0f), 34, false },
    { ImVec2(424.0f, 186.0f), 35, false },
    { ImVec2(467.0f, 198.0f), 36, false },
    { ImVec2(510.0f, 169.0f), 37, false },
    { ImVec2(592.0f, 167.0f), 38, false },
    { ImVec2(654.0f, 145.0f), 39, false },
    { ImVec2(721.0f, 177.0f), 40, false },
    { ImVec2(779.0f, 157.0f), 41, false },
    { ImVec2(920.0f, 178.0f), 42, false },
    { ImVec2(45.0f, 185.0f), 43, false },
    { ImVec2(120.0f, 197.0f), 44, false },
    { ImVec2(212.0f, 210.0f), 45, false },
    { ImVec2(275.0f, 201.0f), 46, false },
    { ImVec2(325.0f, 181.0f), 47, false },
    { ImVec2(383.0f, 216.0f), 48, false },
    { ImVec2(487.0f, 226.0f), 49, false },
    { ImVec2(529.0f, 203.0f), 50, false },
    { ImVec2(617.0f, 202.0f), 51, false },
    { ImVec2(666.0f, 184.0f), 52, false },
    { ImVec2(735.0f, 225.0f), 53, false },
    { ImVec2(773.0f, 203.0f), 54, false },
    { ImVec2(842.0f, 196.0f), 55, false },
    { ImVec2(956.0f, 235.0f), 56, false },
    { ImVec2(64.0f, 226.0f), 57, false },
    { ImVec2(149.0f, 227.0f), 58, false },
    { ImVec2(199.0f, 270.0f), 59, false },
    { ImVec2(245.0f, 248.0f), 60, false },
    { ImVec2(293.0f, 259.0f), 61, false },
    { ImVec2(341.0f, 235.0f), 62, false },
    { ImVec2(394.0f, 284.0f), 63, false },
    { ImVec2(439.0f, 284.0f), 64, false },
    { ImVec2(475.0f, 260.0f), 65, false },
    { ImVec2(520.0f, 265.0f), 66, false },
    { ImVec2(561.0f, 240.0f), 67, false },
    { ImVec2(640.0f, 237.0f), 68, false },
    { ImVec2(698.0f, 248.0f), 69, false },
    { ImVec2(773.0f, 243.0f), 70, false },
    { ImVec2(834.0f, 234.0f), 71, false },
    { ImVec2(905.0f, 226.0f), 72, false },
    { ImVec2(71.0f, 265.0f), 73, false },
    { ImVec2(106.0f, 290.0f), 74, false },
    { ImVec2(161.0f, 297.0f), 75, false },
    { ImVec2(232.0f, 293.0f), 76, false },
    { ImVec2(256.0f, 322.0f), 77, false },
    { ImVec2(301.0f, 307.0f), 78, false },
    { ImVec2(350.0f, 290.0f), 79, false },
    { ImVec2(438.0f, 335.0f), 80, false },
    { ImVec2(482.0f, 334.0f), 81, false },
    { ImVec2(517.0f, 310.0f), 82, false },
    { ImVec2(561.0f, 322.0f), 83, false },
    { ImVec2(617.0f, 270.0f), 84, false },
    { ImVec2(665.0f, 280.0f), 85, false },
    { ImVec2(714.0f, 295.0f), 86, false },
    { ImVec2(769.0f, 315.0f), 87, false },
    { ImVec2(809.0f, 342.0f), 88, false },
    { ImVec2(819.0f, 291.0f), 89, false },
    { ImVec2(885.0f, 273.0f), 90, false },
    { ImVec2(946.0f, 280.0f), 91, false },
    { ImVec2(57.0f, 310.0f), 92, false },
    { ImVec2(61.0f, 360.0f), 93, false },
    { ImVec2(112.0f, 355.0f), 94, false },
    { ImVec2(183.0f, 343.0f), 95, false },
    { ImVec2(287.0f, 371.0f), 96, false },
    { ImVec2(327.0f, 359.0f), 97, false },
    { ImVec2(368.0f, 342.0f), 98, false },
    { ImVec2(406.0f, 356.0f), 99, false },
    { ImVec2(471.0f, 377.0f), 100, false },
    { ImVec2(519.0f, 356.0f), 101, false },
    { ImVec2(611.0f, 323.0f), 102, false },
    { ImVec2(669.0f, 306.0f), 103, false },
    { ImVec2(729.0f, 347.0f), 104, false },
    { ImVec2(863.0f, 329.0f), 105, false },
    { ImVec2(918.0f, 325.0f), 106, false },
    { ImVec2(972.0f, 319.0f), 107, false },
    { ImVec2(863.0f, 416.0f), 108, false },
    { ImVec2(333.0f, 413.0f), 109, false },
    { ImVec2(374.0f, 375.0f), 110, false },
    { ImVec2(387.0f, 414.0f), 111, false },
    { ImVec2(432.0f, 395.0f), 112, false },
    { ImVec2(484.0f, 408.0f), 113, false },
    { ImVec2(532.0f, 412.0f), 114, false },
    { ImVec2(618.0f, 376.0f), 115, false },
    { ImVec2(735.0f, 417.0f), 116, false },
    { ImVec2(800.0f, 424.0f), 117, false },
    { ImVec2(742.0f, 462.0f), 118, false },
    { ImVec2(955.0f, 444.0f), 119, false },
    { ImVec2(39.0f, 474.0f), 120, false },
    { ImVec2(85.0f, 480.0f), 121, false },
    { ImVec2(133.0f, 472.0f), 122, false },
    { ImVec2(250.0f, 473.0f), 123, false },
    { ImVec2(325.0f, 451.0f), 124, false },
    { ImVec2(443.0f, 422.0f), 125, false },
    { ImVec2(577.0f, 421.0f), 126, false },
    { ImVec2(660.0f, 443.0f), 127, false },
    { ImVec2(783.0f, 595.0f), 128, false },
    { ImVec2(801.0f, 473.0f), 129, false },
    { ImVec2(414.0f, 461.0f), 130, false },
    { ImVec2(468.0f, 447.0f), 131, false },
    { ImVec2(525.0f, 444.0f), 132, false },
    { ImVec2(621.0f, 498.0f), 133, false },
    { ImVec2(687.0f, 484.0f), 134, false },
    { ImVec2(852.0f, 504.0f), 135, false },
    { ImVec2(916.0f, 524.0f), 136, false },
    { ImVec2(213.0f, 502.0f), 137, false },
    { ImVec2(339.0f, 482.0f), 138, false },
    { ImVec2(429.0f, 496.0f), 139, false },
    { ImVec2(516.0f, 489.0f), 140, false },
    { ImVec2(653.0f, 529.0f), 141, false },
    { ImVec2(743.0f, 546.0f), 142, false },
    { ImVec2(815.0f, 553.0f), 143, false },
    { ImVec2(53.0f, 536.0f), 144, false },
    { ImVec2(100.0f, 537.0f), 145, false },
    { ImVec2(138.0f, 530.0f), 146, false },
    { ImVec2(189.0f, 530.0f), 147, false },
    { ImVec2(229.0f, 555.0f), 148, false },
    { ImVec2(269.0f, 531.0f), 149, false },
    { ImVec2(304.0f, 507.0f), 150, false },
    { ImVec2(334.0f, 534.0f), 151, false },
    { ImVec2(368.0f, 506.0f), 152, false },
    { ImVec2(395.0f, 547.0f), 153, false },
    { ImVec2(461.0f, 521.0f), 154, false },
    { ImVec2(492.0f, 551.0f), 155, false },
    { ImVec2(531.0f, 567.0f), 156, false },
    { ImVec2(604.0f, 582.0f), 157, false },
    { ImVec2(667.0f, 566.0f), 158, false },
    { ImVec2(683.0f, 633.0f), 159, false },
    { ImVec2(838.0f, 596.0f), 160, false },
    { ImVec2(897.0f, 570.0f), 161, false },
    { ImVec2(972.0f, 564.0f), 162, false },
    { ImVec2(145.0f, 570.0f), 163, false },
    { ImVec2(199.0f, 587.0f), 164, false },
    { ImVec2(281.0f, 586.0f), 165, false },
    { ImVec2(387.0f, 585.0f), 166, false },
    { ImVec2(445.0f, 591.0f), 167, false },
    { ImVec2(477.0f, 618.0f), 168, false },
    { ImVec2(525.0f, 606.0f), 169, false },
    { ImVec2(608.0f, 630.0f), 170, false },
    { ImVec2(869.0f, 689.0f), 171, false },
    { ImVec2(745.0f, 629.0f), 172, false },
    { ImVec2(852.0f, 646.0f), 173, false },
    { ImVec2(913.0f, 612.0f), 174, false },
    { ImVec2(949.0f, 651.0f), 175, false },
    { ImVec2(54.0f, 615.0f), 176, false },
    { ImVec2(100.0f, 600.0f), 177, false },
    { ImVec2(167.0f, 620.0f), 178, false },
    { ImVec2(241.0f, 620.0f), 179, false },
    { ImVec2(311.0f, 650.0f), 180, false },
    { ImVec2(369.0f, 628.0f), 181, false },
    { ImVec2(394.0f, 656.0f), 182, false },
    { ImVec2(421.0f, 620.0f), 183, false },
    { ImVec2(521.0f, 649.0f), 184, false },
    { ImVec2(598.0f, 700.0f), 185, false },
    { ImVec2(649.0f, 675.0f), 186, false },
    { ImVec2(726.0f, 683.0f), 187, false },
    { ImVec2(804.0f, 675.0f), 188, false },
    { ImVec2(103.0f, 677.0f), 189, false },
    { ImVec2(162.0f, 710.0f), 190, false },
    { ImVec2(191.0f, 670.0f), 191, false },
    { ImVec2(258.0f, 736.0f), 192, false },
    { ImVec2(345.0f, 686.0f), 193, false },
    { ImVec2(366.0f, 718.0f), 194, false },
    { ImVec2(422.0f, 710.0f), 195, false },
    { ImVec2(454.0f, 655.0f), 196, false },
    { ImVec2(469.0f, 690.0f), 197, false },
    { ImVec2(689.0f, 720.0f), 198, false },
    { ImVec2(806.0f, 717.0f), 199, false },
"""

# 3. CONNECTION DATA (UPDATED)
RAW_CONNECTIONS_DATA = """
    { 112, 2, TransportType::BUS },
    { 112, 5, TransportType::BUS },
    { 112, 3, TransportType::BUS },
    { 3, 4, TransportType::BUS },
    { 4, 6, TransportType::BUS },
    { 6, 7, TransportType::BUS },
    { 7, 84, TransportType::BUS },
    { 28, 84, TransportType::BUS },
    { 28, 7, TransportType::BUS },
    { 84, 86, TransportType::BUS },
    { 85, 28, TransportType::BUS },
    { 85, 86, TransportType::BUS },
    { 5, 9, TransportType::BUS },
    { 9, 83, TransportType::BUS },
    { 2, 94, TransportType::BUS },
    { 94, 30, TransportType::BUS },
    { 94, 93, TransportType::BUS },
    { 3, 96, TransportType::BUS },
    { 4, 29, TransportType::BUS },
    { 4, 68, TransportType::BUS },
    { 94, 95, TransportType::BUS },
    { 30, 35, TransportType::BUS },
    { 35, 39, TransportType::BUS },
    { 39, 73, TransportType::BUS },
    { 41, 90, TransportType::BUS },
    { 89, 90, TransportType::BUS },
    { 89, 113, TransportType::BUS },
    { 89, 91, TransportType::BUS },
    { 54, 66, TransportType::BUS },
    { 66, 50, TransportType::BUS },
    { 50, 48, TransportType::BUS },
    { 77, 76, TransportType::BUS },
    { 77, 88, TransportType::BUS },
    { 76, 48, TransportType::BUS },
    { 71, 43, TransportType::BUS },
    { 71, 75, TransportType::BUS },
    { 44, 71, TransportType::BUS },
    { 46, 57, TransportType::BUS },
    { 56, 64, TransportType::BUS },
    { 56, 65, TransportType::BUS },
    { 64, 65, TransportType::BUS },
    { 81, 82, TransportType::BUS },
    { 81, 83, TransportType::BUS },
    { 81, 8, TransportType::BUS },
    { 80, 79, TransportType::BUS },
    { 78, 79, TransportType::BUS },
    { 107, 83, TransportType::BUS },
    { 40, 71, TransportType::BUS },
    { 40, 73, TransportType::BUS },
    { 50, 114, TransportType::BUS },
    { 54, 70, TransportType::BUS },
    { 54, 92, TransportType::BUS },
    { 57, 58, TransportType::BUS },
    { 115, 44, TransportType::BUS },
    { 115, 46, TransportType::BUS },
    { 115, 59, TransportType::IC },
    { 59, 60, TransportType::BUS },
    { 59, 61, TransportType::S_BAHN },
    { 59, 109, TransportType::BUS },
    { 109, 61, TransportType::BUS },
    { 61, 62, TransportType::S_BAHN },
    { 62, 52, TransportType::IC },
    { 62, 63, TransportType::BUS },
    { 61, 87, TransportType::S_BAHN },
    { 87, 88, TransportType::BUS },
    { 87, 52, TransportType::BUS },
    { 63, 52, TransportType::BUS },
    { 52, 51, TransportType::IC },
    { 51, 48, TransportType::IC },
    { 51, 70, TransportType::BUS },
    { 31, 34, TransportType::IC },
    { 34, 33, TransportType::BUS },
    { 34, 32, TransportType::BUS },
    { 31, 32, TransportType::S_BAHN },
    { 30, 93, TransportType::BUS },
    { 32, 93, TransportType::S_BAHN },
    { 43, 114, TransportType::S_BAHN },
    { 112, 10, TransportType::S_BAHN },
    { 112, 96, TransportType::S_BAHN },
    { 96, 29, TransportType::S_BAHN },
    { 10, 37, TransportType::IC },
    { 10, 107, TransportType::BUS },
    { 82, 12, TransportType::S_BAHN },
    { 12, 13, TransportType::S_BAHN },
    { 13, 67, TransportType::BUS },
    { 67, 15, TransportType::BUS },
    { 15, 104, TransportType::S_BAHN },
    { 45, 47, TransportType::BUS },
    { 46, 47, TransportType::S_BAHN },
    { 47, 58, TransportType::BUS },
    { 47, 20, TransportType::S_BAHN },
    { 20, 38, TransportType::BUS },
    { 37, 38, TransportType::BUS },
    { 38, 11, TransportType::S_BAHN },
    { 48, 43, TransportType::GA },
    { 43, 31, TransportType::GA },
    { 31, 112, TransportType::GA },
    { 37, 36, TransportType::S_BAHN },
    { 36, 73, TransportType::BUS },
    { 36, 35, TransportType::S_BAHN },
    { 3, 6, TransportType::S_BAHN },
    { 85, 9, TransportType::S_BAHN },
    { 112, 9, TransportType::IC },
    { 5, 7, TransportType::IC },
    { 7, 68, TransportType::S_BAHN },
    { 43, 113, TransportType::IC },
    { 51, 69, TransportType::S_BAHN },
    { 69, 53, TransportType::S_BAHN },
    { 109, 65, TransportType::BUS },
    { 115, 56, TransportType::BUS },
    { 60, 21, TransportType::IC },
    { 21, 19, TransportType::IC },
    { 21, 22, TransportType::BUS },
    { 45, 46, TransportType::S_BAHN },
    { 45, 75, TransportType::S_BAHN },
    { 45, 72, TransportType::BUS },
    { 72, 74, TransportType::BUS },
    { 74, 20, TransportType::BUS },
    { 72, 37, TransportType::BUS },
    { 75, 73, TransportType::S_BAHN },
    { 19, 18, TransportType::S_BAHN },
    { 18, 98, TransportType::S_BAHN },
    { 98, 111, TransportType::BUS },
    { 11, 78, TransportType::BUS },
    { 11, 108, TransportType::BUS },
    { 108, 107, TransportType::BUS },
    { 69, 70, TransportType::S_BAHN },
    { 21, 24, TransportType::IC },
    { 24, 26, TransportType::S_BAHN },
    { 25, 24, TransportType::BUS },
    { 25, 97, TransportType::BUS },
    { 24, 23, TransportType::BUS },
    { 23, 22, TransportType::BUS },
    { 23, 100, TransportType::S_BAHN },
    { 11, 19, TransportType::S_BAHN },
    { 98, 13, TransportType::IC },
    { 14, 13, TransportType::BUS },
    { 14, 16, TransportType::IC },
    { 16, 103, TransportType::BUS },
    { 12, 110, TransportType::BUS },
    { 15, 110, TransportType::S_BAHN },
    { 105, 67, TransportType::BUS },
    { 105, 14, TransportType::BUS },
    { 14, 99, TransportType::S_BAHN },
    { 16, 102, TransportType::S_BAHN },
    { 102, 106, TransportType::BUS },
    { 101, 106, TransportType::BUS },
    { 101, 102, TransportType::BUS },
    { 106, 14, TransportType::S_BAHN },
    { 106, 16, TransportType::BUS },
    { 99, 100, TransportType::BUS },
    { 97, 24, TransportType::BUS },
    { 25, 26, TransportType::BUS },
    { 97, 21, TransportType::S_BAHN },
    { 76, 44, TransportType::S_BAHN },
    { 49, 91, TransportType::S_BAHN },
    { 49, 92, TransportType::BUS },
    { 50, 54, TransportType::S_BAHN },
    { 8, 80, TransportType::S_BAHN },
    { 83, 82, TransportType::S_BAHN },
    { 91, 55, TransportType::S_BAHN },
    { 41, 89, TransportType::BUS },
    { 55, 41, TransportType::BUS },
    { 89, 55, TransportType::S_BAHN },
    { 41, 33, TransportType::BUS },
    { 98, 17, TransportType::BUS },
    { 17, 13, TransportType::BUS },
    { 111, 99, TransportType::BUS },
    { 80, 98, TransportType::BUS },
    { 44, 75, TransportType::IC },
    { 75, 72, TransportType::BUS },
    { 90, 31, TransportType::S_BAHN },
    { 101, 99, TransportType::BUS },
    { 86, 82, TransportType::S_BAHN },
    { 68, 29, TransportType::IC },
    { 94, 96, TransportType::S_BAHN },
    { 30, 2, TransportType::BUS },
    { 104, 27, TransportType::BUS },
    { 103, 104, TransportType::BUS },
    { 117, 49, TransportType::BUS },
    { 117, 91, TransportType::BUS },
    { 117, 92, TransportType::S_BAHN },
    { 55, 33, TransportType::IC },
    { 27, 15, TransportType::BUS },
    { 15, 16, TransportType::IC },
    { 110, 13, TransportType::BUS },
    { 77, 116, TransportType::BUS },
    { 66, 116, TransportType::S_BAHN },
    { 66, 48, TransportType::S_BAHN },
    { 35, 31, TransportType::BUS },
    { 116, 52, TransportType::S_BAHN },
"""

def parse_cpp_connections(raw_data):
    """Parses C++ connection structs: { u, v, TransportType::TYPE }"""
    edges = []
    pattern = re.compile(r'\{\s*(\d+)\s*,\s*(\d+)\s*,\s*TransportType::([A-Z_]+)\s*\}')
    matches = pattern.findall(raw_data)

    type_map = {
        "BUS": "bus", "S_BAHN": "s_bahn", "IC": "ic",
        "GA": "ga", "HALBTAX": "halbtax",
        "UNDERGROUND": "underground", "TAXI": "taxi"
    }
    for u_str, v_str, type_str in matches:
        edges.append((int(u_str), int(v_str), type_map.get(type_str, "bus")))
    return edges

def load_cpp_nodes(raw_data, has_names=False, scale=1.0):
    """Parses C++ node structs with optional LEFT-SHIFT OFFSET"""
    p_pos = {}
    p_names = {}

    if has_names:
        pattern = re.compile(r'\{\s*ImVec2\s*\(\s*([\d\.]+)[f]?\s*,\s*([\d\.]+)[f]?\s*\)\s*,\s*(\d+)\s*,\s*false\s*,\s*"([^"]+)"\s*\}')
    else:
        pattern = re.compile(r'\{\s*ImVec2\s*\(\s*([\d\.]+)[f]?\s*,\s*([\d\.]+)[f]?\s*\)\s*,\s*(\d+)\s*,\s*false\s*\}')

    matches = pattern.findall(raw_data)
    nodes_found = []

    # === OFFSET SETTINGS ===
    OFFSET_X = 0.0  # Reset to 0 since input coords are final
    OFFSET_Y = 0.0

    for match in matches:
        x_str, y_str, id_str = match[0], match[1], match[2]
        node_id = int(id_str)

        # Apply Scale and Offset
        x = (float(x_str) * scale) - OFFSET_X
        y = (float(y_str) * scale) - OFFSET_Y

        p_pos[node_id] = [x, y]
        nodes_found.append(node_id)

        if has_names:
            p_names[node_id] = match[3]
        else:
            p_names[node_id] = ""

    return sorted(nodes_found), p_pos, p_names

# INITIALIZE DATA
if LOAD_SWISS_MAP:
    print("Loading SWISS Map (Scale 1.0x, Shift 0px)...")
    nodes_list, loaded_pos, loaded_names = load_cpp_nodes(CPP_SWISS_NODES_DATA, has_names=True, scale=1.0)
else:
    print("Loading ORIGINAL Map...")
    nodes_list, loaded_pos, loaded_names = load_cpp_nodes(CPP_ORIG_NODES_DATA, has_names=False, scale=1.0)

edges_list = parse_cpp_connections(RAW_CONNECTIONS_DATA)

# ================= GUI APP =================
class MapEditor:
    def __init__(self, root, img_path):
        self.root = root
        self.root.title("Scotland Yard Swiss - Map Node Editor")

        self.orig_img = None
        self.width = CANVAS_WIDTH
        self.height = CANVAS_HEIGHT

        # 1. SETUP VARIABLES
        self.physics_running = False
        self.velocities = {n: [0.0, 0.0] for n in nodes_list}
        self.node_pos = loaded_pos
        self.node_names = loaded_names

        self.node_items = {}
        self.selected_node = None
        self.clicked_node_id = None

        # 2. LOAD IMAGE
        try:
            if os.path.exists(img_path):
                pil_image = Image.open(img_path)
                self.pil_bg = pil_image.copy() # Store for PNG Export
                self.width, self.height = pil_image.size
                self.orig_img = ImageTk.PhotoImage(pil_image)
            else:
                print(f"Warning: {img_path} not found. Using gray background.")
        except Exception as e:
            print(f"[ERROR] Could not load image: {e}")

        # 3. GUI LAYOUT
        frame_btns = tk.Frame(root, bg="gray")
        frame_btns.pack(side=tk.BOTTOM, fill=tk.X)

        btn_export = tk.Button(frame_btns, text=f"Export C++", command=self.export_cpp)
        btn_export.pack(side="left", padx=5, pady=5)

        btn_png = tk.Button(frame_btns, text=f"Export PNG", command=self.export_png)
        btn_png.pack(side="left", padx=5, pady=5)

        self.btn_physics = tk.Button(frame_btns, text="Start Physics (Bus Only)", command=self.toggle_physics)
        self.btn_physics.pack(side="left", padx=5, pady=5)

        lbl_info = tk.Label(frame_btns, text="Right-click (Empty) to Add Node | Right-click (Node) to Connect/Rename", bg="gray", fg="white")
        lbl_info.pack(side="right", padx=10)

        # SCROLLBARS
        frame_canvas = tk.Frame(root)
        frame_canvas.pack(side=tk.TOP, fill=tk.BOTH, expand=True)

        vbar = tk.Scrollbar(frame_canvas, orient=tk.VERTICAL)
        vbar.pack(side=tk.RIGHT, fill=tk.Y)
        hbar = tk.Scrollbar(frame_canvas, orient=tk.HORIZONTAL)
        hbar.pack(side=tk.BOTTOM, fill=tk.X)

        self.canvas = tk.Canvas(frame_canvas, width=1200, height=800, bg="grey",
                                scrollregion=(0, 0, self.width, self.height),
                                yscrollcommand=vbar.set, xscrollcommand=hbar.set)
        self.canvas.pack(side=tk.TOP, fill=tk.BOTH, expand=True)

        vbar.config(command=self.canvas.yview)
        hbar.config(command=self.canvas.xview)

        # 4. DRAW INITIAL
        if self.orig_img:
            self.canvas.create_image(0, 0, image=self.orig_img, anchor="nw", tags="bg")

        self.draw_edges()
        self.draw_nodes()

        # 5. MENUS
        self.node_menu = Menu(self.root, tearoff=0)
        self.node_menu.add_command(label="Rename Node", command=self.rename_node_context)
        self.node_menu.add_separator()
        self.node_menu.add_command(label="Delete Node", command=self.delete_selected_node_context)

        self.bg_menu = Menu(self.root, tearoff=0)
        self.bg_menu.add_command(label="Add Node Here", command=self.add_node_context)

        # 6. BINDINGS
        self.canvas.tag_bind("node", "<ButtonPress-1>", self.on_press)
        self.canvas.tag_bind("node", "<B1-Motion>", self.on_drag)
        self.canvas.tag_bind("node", "<ButtonRelease-1>", self.on_release)

        self.canvas.bind("<Button-2>", self.on_right_click)
        self.canvas.bind("<Button-3>", self.on_right_click)

    # ================= CONTEXT MENUS =================

    def on_right_click(self, event):
        canvas_x = self.canvas.canvasx(event.x)
        canvas_y = self.canvas.canvasy(event.y)

        items = self.canvas.find_overlapping(canvas_x-5, canvas_y-5, canvas_x+5, canvas_y+5)
        found_node_id = None
        for item in items:
            tags = self.canvas.gettags(item)
            for tag in tags:
                if tag.startswith("n") and tag[1:].isdigit():
                    found_node_id = int(tag[1:])
                    break
            if found_node_id is not None:
                break

        if found_node_id is not None:
            self.show_node_menu(event, found_node_id)
        else:
            self.click_x = canvas_x
            self.click_y = canvas_y
            self.bg_menu.post(event.x_root, event.y_root)

    def show_node_menu(self, event, node_id):
        self.clicked_node_id = node_id
        self.node_menu.delete(0, "end")

        current_name = self.node_names.get(node_id, "")
        display_name = f"Rename '{current_name}'" if current_name else "Rename Node"
        self.node_menu.add_command(label=display_name, command=self.rename_node_context)
        self.node_menu.add_command(label=f"Delete Node {node_id}", command=self.delete_selected_node_context)

        if self.selected_node is not None and self.selected_node != node_id:
            self.node_menu.add_separator()
            existing_edges = []
            for i, (u, v, t) in enumerate(edges_list):
                if (u == self.selected_node and v == node_id) or (v == self.selected_node and u == node_id):
                    existing_edges.append((i, t))

            if not existing_edges:
                connect_menu = Menu(self.node_menu, tearoff=0)
                for t_name in COLORS.keys():
                    connect_menu.add_command(label=f"Add {t_name}", command=lambda t=t_name: self.add_edge_context(t))
                self.node_menu.add_cascade(label=f"Connect {self.selected_node} -> {node_id}", menu=connect_menu)
            else:
                for idx, t_type in existing_edges:
                    self.node_menu.add_command(label=f"Remove {t_type} link", command=lambda i=idx: self.remove_edge_context(i))

        self.node_menu.post(event.x_root, event.y_root)

    def add_node_context(self):
        new_id = 1
        if nodes_list:
            new_id = max(nodes_list) + 1

        nodes_list.append(new_id)
        nodes_list.sort()

        self.node_pos[new_id] = [float(self.click_x), float(self.click_y)]
        self.velocities[new_id] = [0.0, 0.0]
        self.node_names[new_id] = ""

        self.draw_single_node(new_id)
        self.canvas.tag_raise("node")
        print(f"Added Node {new_id}")

    def rename_node_context(self):
        if self.clicked_node_id is None: return
        current_val = self.node_names.get(self.clicked_node_id, "")
        new_name = simpledialog.askstring("Rename Node", f"Enter name for Node {self.clicked_node_id}:", initialvalue=current_val, parent=self.root)

        if new_name is not None:
            self.node_names[self.clicked_node_id] = new_name
            self.draw_single_node(self.clicked_node_id)
            print(f"Node {self.clicked_node_id} renamed to '{new_name}'")

    def delete_selected_node_context(self):
        if self.clicked_node_id is None: return
        target = self.clicked_node_id

        if target in nodes_list: nodes_list.remove(target)
        if target in self.node_pos: del self.node_pos[target]
        if target in self.velocities: del self.velocities[target]
        if target in self.node_names: del self.node_names[target]

        global edges_list
        edges_list = [e for e in edges_list if e[0] != target and e[1] != target]

        if target in self.node_items:
            oval, txt = self.node_items[target]
            self.canvas.delete(oval)
            self.canvas.delete(txt)
            del self.node_items[target]

        if self.selected_node == target:
            self.selected_node = None

        self.draw_edges()
        print(f"Deleted Node {target}")

    def add_edge_context(self, transport_type):
        u, v = self.selected_node, self.clicked_node_id
        if u is None or v is None: return

        edges_list.append((u, v, transport_type))
        self.draw_edges()
        print(f"Added Edge {u}-{v} ({transport_type})")

    def remove_edge_context(self, edge_index):
        try:
            global edges_list
            if 0 <= edge_index < len(edges_list):
                del edges_list[edge_index]
                self.draw_edges()
                print("Edge removed")
        except IndexError:
            pass

    # ================= PHYSICS & DRAWING =================

    def toggle_physics(self):
        if self.physics_running:
            self.physics_running = False
            self.btn_physics.config(text="Start Physics (Bus Only)")
        else:
            self.physics_running = True
            self.btn_physics.config(text="Stop Physics")
            self.run_physics_loop()

    def run_physics_loop(self):
        if not self.physics_running:
            return

        forces = {n: [0.0, 0.0] for n in nodes_list}

        # Repulsion
        for i in nodes_list:
            if i not in self.node_pos: continue
            pos_i = self.node_pos[i]
            for j in nodes_list:
                if i == j or j not in self.node_pos: continue
                pos_j = self.node_pos[j]

                dx = pos_i[0] - pos_j[0]
                dy = pos_i[1] - pos_j[1]
                dist_sq = dx*dx + dy*dy

                if dist_sq < 0.1: dist_sq = 0.1
                if dist_sq < 40000:
                    force = PHYSICS_REPULSION / dist_sq
                    dist = math.sqrt(dist_sq)
                    forces[i][0] += (dx / dist) * force
                    forces[i][1] += (dy / dist) * force

        # Attraction (Bus)
        for u, v, t in edges_list:
            if 'bus' not in t.lower(): continue
            if u not in self.node_pos or v not in self.node_pos: continue

            pos_u = self.node_pos[u]
            pos_v = self.node_pos[v]

            dx = pos_v[0] - pos_u[0]
            dy = pos_v[1] - pos_u[1]
            dist = math.sqrt(dx*dx + dy*dy)

            force = PHYSICS_SPRING_K * dist
            fx = (dx / dist) * force
            fy = (dy / dist) * force

            forces[u][0] += fx
            forces[u][1] += fy
            forces[v][0] -= fx
            forces[v][1] -= fy

        # Integrate
        for n in nodes_list:
            if n == self.selected_node: continue
            if n not in self.node_pos: continue
            if n not in self.velocities: self.velocities[n] = [0.0, 0.0]

            self.velocities[n][0] = (self.velocities[n][0] + forces[n][0] * PHYSICS_DT) * PHYSICS_DAMPING
            self.velocities[n][1] = (self.velocities[n][1] + forces[n][1] * PHYSICS_DT) * PHYSICS_DAMPING

            self.node_pos[n][0] += self.velocities[n][0] * PHYSICS_DT
            self.node_pos[n][1] += self.velocities[n][1] * PHYSICS_DT

        self.draw_edges()
        self.draw_nodes()
        self.root.after(16, self.run_physics_loop)

    def draw_single_node(self, node):
        if node in self.node_pos:
            x, y = self.node_pos[node]
            r = 5

            text_y = y-r-5
            name_str = self.node_names.get(node, "")
            display_text = f"{node}\n{name_str}" if name_str else str(node)

            if node in self.node_items:
                oval, txt = self.node_items[node]
                self.canvas.coords(oval, x-r, y-r, x+r, y+r)
                self.canvas.coords(txt, x, text_y)
                self.canvas.itemconfig(txt, text=display_text)
                self.canvas.itemconfig(txt,anchor ="s")
            else:
                item = self.canvas.create_oval(x-r, y-r, x+r, y+r, fill="white", outline="black", tags=("node", f"n{node}"))

                text = self.canvas.create_text(x, text_y, text=display_text, font=("Arial", 8), anchor ="s",tags=("node", f"n{node}", "text"))
                self.node_items[node] = (item, text)

    def draw_nodes(self):
        for node in nodes_list:
            self.draw_single_node(node)
            if node in self.node_items:
                item, text = self.node_items[node]
                if node == self.selected_node:
                    self.canvas.itemconfig(item, outline="red", width=3)
                else:
                    self.canvas.itemconfig(item, outline="black", width=1)

    def draw_edges(self):
        self.canvas.delete("edge")
        for u, v, t in edges_list:
            if u in self.node_pos and v in self.node_pos:
                x1, y1 = self.node_pos[u]
                x2, y2 = self.node_pos[v]
                color = COLORS.get(t, DEFAULT_COLOR)
                width = 5 if t in ['ic', 's_bahn'] else 5
                self.canvas.create_line(x1, y1, x2, y2, fill=color, width=width, tags="edge")
        self.canvas.tag_lower("edge")
        self.canvas.tag_lower("bg")
        self.canvas.tag_raise("node")

    def on_press(self, event):
        closest = self.canvas.find_closest(self.canvas.canvasx(event.x), self.canvas.canvasy(event.y))
        tags = self.canvas.gettags(closest)
        for tag in tags:
            if tag.startswith("n") and tag[1:].isdigit():
                self.selected_node = int(tag[1:])
                self.draw_nodes()
                break

    def on_drag(self, event):
        if self.selected_node is not None:
            self.node_pos[self.selected_node] = [float(self.canvas.canvasx(event.x)), float(self.canvas.canvasy(event.y))]
            self.velocities[self.selected_node] = [0.0, 0.0]
            self.draw_nodes()
            self.draw_edges()

    def on_release(self, event):
        pass

    def export_cpp(self):
        scale = 1
        print(f"Exporting to {OUTPUT_FILE}...")
        with open(OUTPUT_FILE, "w") as f:
            f.write("// AUTO-GENERATED MAP DATA\n")
            f.write("#include <map>\n#include <vector>\n#include <string>\n#include <imgui.h>\n\n")

            f.write("struct Node {\n    ImVec2 pos;\n    int index = -1;\n    bool marked = false;\n    std::string name = \"\";\n};\n\n")
            f.write("enum class TransportType {\n    BUS,\n    S_BAHN,\n    IC,\n    GA,\n    HALBTAX,\n    TAXI,\n    UNDERGROUND\n};\n\n")

            f.write("std::vector<Node> nodes = {\n")
            for node in sorted(nodes_list):
                if node in self.node_pos:
                    ox, oy = self.node_pos[node]
                    x = ox * scale
                    y = oy * scale
                    name_val = self.node_names.get(node, "")
                    name_val = name_val.replace('"', '\\"')
                    f.write(f"    {{ ImVec2({int(x)}.0f, {int(y)}.0f), {node}, false, \"{name_val}\" }},\n")
            f.write("};\n\n")

            f.write("struct Connection {\n    int from;\n    int to;\n    TransportType type;\n};\n\n")
            f.write("std::vector<Connection> mapConnections = {\n")
            for u, v, t in edges_list:
                cpp_type = CPP_ENUM_MAP.get(t, "TransportType::BUS")
                f.write(f"    {{ {u}, {v}, {cpp_type} }},\n")
            f.write("};\n")
        print("Done! Check 'game_board_data.cpp'.")

    def export_png(self):
        scale = 1

        w = self.width * scale
        h = self.height * scale
        # Create base image
        if hasattr(self, 'pil_bg'):
            # Create a blank canvas matching the defined dimensions
            w,h = self.pil_bg.size
            img = Image.new("RGBA", (w, h), (200, 200, 200, 255))
            # Paste the background (if it's smaller, it pastes at top-left)
            # You might want to resize it if it's meant to cover the whole area
            # img.paste(self.pil_bg, (0,0))
            # Or resizing:
            # PASTE WITHOUT RESIZING to match GUI exactly
            #img = self.pil_bg.resize((w, h), Image.Resampling.LANCZOS)
            img.paste(self.pil_bg, (0,0))

        else:

            img = Image.new("RGBA", (w,h), "white")

        draw = ImageDraw.Draw(img)
        try:
            # Base size 12 -> scaled size
            font_size = int(12 * scale)
            font = ImageFont.truetype("arial.ttf", font_size)
        except IOError:
            # Fallback if arial is not found
            try:
                font = ImageFont.truetype("DejaVuSans.ttf", font_size)
            except IOError:
                print("Warning: Could not load TrueType font. Text might be pixelated.")
                font = ImageFont.load_default()
        # Draw Edges
        for u, v, t in edges_list:
            if u in self.node_pos and v in self.node_pos:
                x1, y1 = self.node_pos[u]
                x2, y2 = self.node_pos[v]

                sx1, sy1 = x1 * scale, y1 * scale
                sx2, sy2 = x2 * scale, y2 * scale
                base_w = 5
                c = COLORS.get(t, "#000000")
                w = 3 if t in ['ic', 's_bahn'] else 3
                draw.line([(sx1, sy1), (sx2, sy2)], fill=c, width=base_w * scale)

        # Draw Nodes
        # for n in nodes_list:
        #     if n in self.node_pos:
        #         ox, oy = self.node_pos[n]
        #         r = 5 * scale
        #         x = ox * scale
        #         y = oy * scale

        #         # Draw Circle
        #         draw.ellipse([x-r, y-r, x+r, y+r], fill="white", outline="black", width=2)

        #         # Draw Text
        #         name = self.node_names.get(n, "")
        #         txt = f"{n}\n{name}" if name else str(n)

        #         # Rough center positioning for text
        #         # For better centering, use draw.textbbox in newer Pillow, but this is safe default
        #         text_y = y-r-(5*scale)
        #         draw.text(
        #             (x, text_y),
        #             txt,
        #             fill="black",
        #             font=font,
        #             anchor="ms",
        #             align="center",
        #             stroke_width=int(1 * scale), # Optional: adds small white border to text
        #             stroke_fill="white"
        #         )


                #draw.text((x+r+2, y-r), txt, fill="black")

        img.save(PNG_OUTPUT_FILE)
        print(f"Saved graph to {PNG_OUTPUT_FILE}")
        messagebox.showinfo("Export PNG", f"Successfully saved to {PNG_OUTPUT_FILE}")

if __name__ == "__main__":
    root = tk.Tk()
    app = MapEditor(root, IMAGE_FILE)
    root.mainloop()
