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
IMAGE_FILE = "map_large.png"  # Ensure this file exists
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
     nodes  = {

    { ImVec2(317.0f, 78.0f), 1, false },
    { ImVec2(781.0f, 42.0f), 2, false },
    { ImVec2(1083.0f, 49.0f), 3, false },
    { ImVec2(1267.0f, 37.0f), 4, false },
    { ImVec2(1995.0f, 58.0f), 5, false },
    { ImVec2(2224.0f, 58.0f), 6, false },
    { ImVec2(2443.0f, 73.0f), 7, false },
    { ImVec2(213.0f, 185.0f), 8, false },
    { ImVec2(402.0f, 189.0f), 9, false },
    { ImVec2(932.0f, 176.0f), 10, false },
    { ImVec2(1071.0f, 201.0f), 11, false },
    { ImVec2(1184.0f, 177.0f), 12, false },
    { ImVec2(1397.0f, 169.0f), 13, false },
    { ImVec2(1613.0f, 124.0f), 14, false },
    { ImVec2(1831.0f, 104.0f), 15, false },
    { ImVec2(2039.0f, 182.0f), 16, false },
    { ImVec2(2427.0f, 250.0f), 17, false },
    { ImVec2(110.0f, 270.0f), 18, false },
    { ImVec2(288.0f, 288.0f), 19, false },
    { ImVec2(500.0f, 235.0f), 20, false },
    { ImVec2(725.0f, 325.0f), 21, false },
    { ImVec2(1081.0f, 361.0f), 22, false },
    { ImVec2(1252.0f, 271.0f), 23, false },
    { ImVec2(1522.0f, 281.0f), 24, false },
    { ImVec2(1641.0f, 311.0f), 25, false },
    { ImVec2(1815.0f, 178.0f), 26, false },
    { ImVec2(1845.0f, 282.0f), 27, false },
    { ImVec2(1923.0f, 243.0f), 28, false },
    { ImVec2(2221.0f, 305.0f), 29, false },
    { ImVec2(2505.0f, 290.0f), 30, false },
    { ImVec2(188.0f, 350.0f), 31, false },
    { ImVec2(441.0f, 410.0f), 32, false },
    { ImVec2(626.0f, 377.0f), 33, false },
    { ImVec2(948.0f, 412.0f), 34, false },
    { ImVec2(1135.0f, 457.0f), 35, false },
    { ImVec2(1212.0f, 469.0f), 36, false },
    { ImVec2(1326.0f, 368.0f), 37, false },
    { ImVec2(1577.0f, 376.0f), 38, false },
    { ImVec2(1693.0f, 357.0f), 39, false },
    { ImVec2(1892.0f, 442.0f), 40, false },
    { ImVec2(1977.0f, 404.0f), 41, false },
    { ImVec2(2434.0f, 406.0f), 42, false },
    { ImVec2(67.0f, 444.0f), 43, false },
    { ImVec2(319.0f, 496.0f), 44, false },
    { ImVec2(505.0f, 525.0f), 45, false },
    { ImVec2(659.0f, 479.0f), 46, false },
    { ImVec2(782.0f, 444.0f), 47, false },
    { ImVec2(981.0f, 536.0f), 48, false },
    { ImVec2(1277.0f, 542.0f), 49, false },
    { ImVec2(1400.0f, 465.0f), 50, false },
    { ImVec2(1649.0f, 488.0f), 51, false },
    { ImVec2(1775.0f, 456.0f), 52, false },
    { ImVec2(1912.0f, 534.0f), 53, false },
    { ImVec2(2008.0f, 502.0f), 54, false },
    { ImVec2(2227.0f, 500.0f), 55, false },
    { ImVec2(2517.0f, 526.0f), 56, false },
    { ImVec2(152.0f, 541.0f), 57, false },
    { ImVec2(395.0f, 570.0f), 58, false },
    { ImVec2(440.0f, 628.0f), 59, false },
    { ImVec2(539.0f, 614.0f), 60, false },
    { ImVec2(706.0f, 638.0f), 61, false },
    { ImVec2(791.0f, 609.0f), 62, false },
    { ImVec2(1003.0f, 714.0f), 63, false },
    { ImVec2(1132.0f, 692.0f), 64, false },
    { ImVec2(1265.0f, 667.0f), 65, false },
    { ImVec2(1345.0f, 647.0f), 66, false },
    { ImVec2(1493.0f, 621.0f), 67, false },
    { ImVec2(1666.0f, 586.0f), 68, false },
    { ImVec2(1826.0f, 575.0f), 69, false },
    { ImVec2(2015.0f, 607.0f), 70, false },
    { ImVec2(2198.0f, 609.0f), 71, false },
    { ImVec2(2384.0f, 630.0f), 72, false },
    { ImVec2(149.0f, 642.0f), 73, false },
    { ImVec2(233.0f, 740.0f), 74, false },
    { ImVec2(356.0f, 706.0f), 75, false },
    { ImVec2(509.0f, 703.0f), 76, false },
    { ImVec2(611.0f, 790.0f), 77, false },
    { ImVec2(741.0f, 766.0f), 78, false },
    { ImVec2(831.0f, 750.0f), 79, false },
    { ImVec2(1038.0f, 793.0f), 80, false },
    { ImVec2(1224.0f, 820.0f), 81, false },
    { ImVec2(1294.0f, 777.0f), 82, false },
    { ImVec2(1461.0f, 745.0f), 83, false },
    { ImVec2(1578.0f, 698.0f), 84, false },
    { ImVec2(1676.0f, 664.0f), 85, false },
    { ImVec2(1849.0f, 728.0f), 86, false },
    { ImVec2(2029.0f, 776.0f), 87, false },
    { ImVec2(2114.0f, 792.0f), 88, false },
    { ImVec2(2186.0f, 731.0f), 89, false },
    { ImVec2(2308.0f, 734.0f), 90, false },
    { ImVec2(2489.0f, 740.0f), 91, false },
    { ImVec2(85.0f, 834.0f), 92, false },
    { ImVec2(95.0f, 900.0f), 93, false },
    { ImVec2(248.0f, 869.0f), 94, false },
    { ImVec2(328.0f, 852.0f), 95, false },
    { ImVec2(708.0f, 900.0f), 96, false },
    { ImVec2(772.0f, 881.0f), 97, false },
    { ImVec2(879.0f, 843.0f), 98, false },
    { ImVec2(987.0f, 855.0f), 99, false },
    { ImVec2(1159.0f, 914.0f), 100, false },
    { ImVec2(1332.0f, 849.0f), 101, false },
    { ImVec2(1558.0f, 762.0f), 102, false },
    { ImVec2(1702.0f, 740.0f), 103, false },
    { ImVec2(1850.0f, 812.0f), 104, false },
    { ImVec2(2257.0f, 846.0f), 105, false },
    { ImVec2(2410.0f, 869.0f), 106, false },
    { ImVec2(2526.0f, 873.0f), 107, false },
    { ImVec2(2217.0f, 1016.0f), 108, false },
    { ImVec2(813.0f, 1034.0f), 109, false },
    { ImVec2(939.0f, 918.0f), 110, false },
    { ImVec2(1014.0f, 1002.0f), 111, false },
    { ImVec2(1059.0f, 974.0f), 112, false },
    { ImVec2(1232.0f, 985.0f), 113, false },
    { ImVec2(1354.0f, 942.0f), 114, false },
    { ImVec2(1555.0f, 882.0f), 115, false },
    { ImVec2(1852.0f, 983.0f), 116, false },
    { ImVec2(2056.0f, 1060.0f), 117, false },
    { ImVec2(1855.0f, 1104.0f), 118, false },
    { ImVec2(2473.0f, 1141.0f), 119, false },
    { ImVec2(78.0f, 1216.0f), 120, false },
    { ImVec2(168.0f, 1221.0f), 121, false },
    { ImVec2(291.0f, 1214.0f), 122, false },
    { ImVec2(609.0f, 1207.0f), 123, false },
    { ImVec2(787.0f, 1164.0f), 124, false },
    { ImVec2(1118.0f, 1058.0f), 125, false },
    { ImVec2(1439.0f, 1004.0f), 126, false },
    { ImVec2(1675.0f, 1059.0f), 127, false },
    { ImVec2(1973.0f, 1406.0f), 128, false },
    { ImVec2(2041.0f, 1129.0f), 129, false },
    { ImVec2(1062.0f, 1178.0f), 130, false },
    { ImVec2(1160.0f, 1111.0f), 131, false },
    { ImVec2(1362.0f, 1107.0f), 132, false },
    { ImVec2(1582.0f, 1215.0f), 133, false },
    { ImVec2(1744.0f, 1160.0f), 134, false },
    { ImVec2(2118.0f, 1198.0f), 135, false },
    { ImVec2(2412.0f, 1311.0f), 136, false },
    { ImVec2(497.0f, 1310.0f), 137, false },
    { ImVec2(844.0f, 1240.0f), 138, false },
    { ImVec2(1050.0f, 1254.0f), 139, false },
    { ImVec2(1358.0f, 1228.0f), 140, false },
    { ImVec2(1643.0f, 1253.0f), 141, false },
    { ImVec2(1852.0f, 1294.0f), 142, false },
    { ImVec2(2042.0f, 1268.0f), 143, false },
    { ImVec2(111.0f, 1437.0f), 144, false },
    { ImVec2(198.0f, 1429.0f), 145, false },
    { ImVec2(320.0f, 1420.0f), 146, false },
    { ImVec2(410.0f, 1399.0f), 147, false },
    { ImVec2(538.0f, 1380.0f), 148, false },
    { ImVec2(645.0f, 1365.0f), 149, false },
    { ImVec2(765.0f, 1317.0f), 150, false },
    { ImVec2(825.0f, 1381.0f), 151, false },
    { ImVec2(910.0f, 1321.0f), 152, false },
    { ImVec2(958.0f, 1392.0f), 153, false },
    { ImVec2(1172.0f, 1345.0f), 154, false },
    { ImVec2(1244.0f, 1438.0f), 155, false },
    { ImVec2(1385.0f, 1440.0f), 156, false },
    { ImVec2(1511.0f, 1449.0f), 157, false },
    { ImVec2(1711.0f, 1365.0f), 158, false },
    { ImVec2(1719.0f, 1643.0f), 159, false },
    { ImVec2(2128.0f, 1440.0f), 160, false },
    { ImVec2(2294.0f, 1420.0f), 161, false },
    { ImVec2(2530.0f, 1426.0f), 162, false },
    { ImVec2(308.0f, 1488.0f), 163, false },
    { ImVec2(436.0f, 1487.0f), 164, false },
    { ImVec2(675.0f, 1525.0f), 165, false },
    { ImVec2(925.0f, 1470.0f), 166, false },
    { ImVec2(1121.0f, 1508.0f), 167, false },
    { ImVec2(1192.0f, 1559.0f), 168, false },
    { ImVec2(1381.0f, 1537.0f), 169, false },
    { ImVec2(1492.0f, 1552.0f), 170, false },
    { ImVec2(2245.0f, 1820.0f), 171, false },
    { ImVec2(1910.0f, 1541.0f), 172, false },
    { ImVec2(2170.0f, 1620.0f), 173, false },
    { ImVec2(2387.0f, 1555.0f), 174, false },
    { ImVec2(2503.0f, 1647.0f), 175, false },
    { ImVec2(71.0f, 1611.0f), 176, false },
    { ImVec2(176.0f, 1588.0f), 177, false },
    { ImVec2(362.0f, 1574.0f), 178, false },
    { ImVec2(582.0f, 1595.0f), 179, false },
    { ImVec2(719.0f, 1624.0f), 180, false },
    { ImVec2(863.0f, 1584.0f), 181, false },
    { ImVec2(931.0f, 1604.0f), 182, false },
    { ImVec2(1061.0f, 1547.0f), 183, false },
    { ImVec2(1307.0f, 1647.0f), 184, false },
    { ImVec2(1450.0f, 1747.0f), 185, false },
    { ImVec2(1609.0f, 1713.0f), 186, false },
    { ImVec2(1843.0f, 1658.0f), 187, false },
    { ImVec2(2074.0f, 1662.0f), 188, false },
    { ImVec2(179.0f, 1759.0f), 189, false },
    { ImVec2(289.0f, 1824.0f), 190, false },
    { ImVec2(437.0f, 1705.0f), 191, false },
    { ImVec2(471.0f, 1857.0f), 192, false },
    { ImVec2(818.0f, 1718.0f), 193, false },
    { ImVec2(859.0f, 1767.0f), 194, false },
    { ImVec2(965.0f, 1760.0f), 195, false },
    { ImVec2(1116.0f, 1681.0f), 196, false },
    { ImVec2(1137.0f, 1785.0f), 197, false },
    { ImVec2(1714.0f, 1873.0f), 198, false },
    { ImVec2(2101.0f, 1858.0f), 199, false },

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
    { 1, 8, TransportType::BUS },
    { 1, 9, TransportType::BUS },
    { 1, 46, TransportType::S_BAHN },
    { 1, 46, TransportType::IC },
    { 1, 58, TransportType::S_BAHN },
    { 2, 10, TransportType::BUS },
    { 2, 20, TransportType::BUS },
    { 3, 4, TransportType::BUS },
    { 3, 11, TransportType::BUS },
    { 3, 12, TransportType::BUS },
    { 3, 22, TransportType::S_BAHN },
    { 3, 23, TransportType::S_BAHN },
    { 4, 13, TransportType::BUS },
    { 5, 15, TransportType::BUS },
    { 5, 16, TransportType::BUS },
    { 6, 7, TransportType::BUS },
    { 6, 29, TransportType::BUS },
    { 7, 17, TransportType::BUS },
    { 7, 42, TransportType::S_BAHN },
    { 8, 18, TransportType::BUS },
    { 8, 19, TransportType::BUS },
    { 9, 19, TransportType::BUS },
    { 9, 20, TransportType::BUS },
    { 10, 11, TransportType::BUS },
    { 10, 21, TransportType::BUS },
    { 10, 34, TransportType::BUS },
    { 11, 22, TransportType::BUS },
    { 12, 23, TransportType::BUS },
    { 13, 14, TransportType::S_BAHN },
    { 13, 23, TransportType::BUS },
    { 13, 23, TransportType::S_BAHN },
    { 13, 24, TransportType::BUS },
    { 13, 46, TransportType::IC },
    { 13, 52, TransportType::S_BAHN },
    { 13, 67, TransportType::IC },
    { 13, 89, TransportType::IC },
    { 14, 15, TransportType::BUS },
    { 14, 15, TransportType::S_BAHN },
    { 14, 25, TransportType::BUS },
    { 15, 16, TransportType::BUS },
    { 15, 26, TransportType::BUS },
    { 15, 28, TransportType::BUS },
    { 15, 29, TransportType::S_BAHN },
    { 15, 41, TransportType::S_BAHN },
    { 16, 28, TransportType::BUS },
    { 16, 29, TransportType::BUS },
    { 17, 29, TransportType::BUS },
    { 17, 30, TransportType::BUS },
    { 18, 31, TransportType::BUS },
    { 18, 43, TransportType::BUS },
    { 19, 32, TransportType::BUS },
    { 20, 33, TransportType::BUS },
    { 21, 33, TransportType::BUS },
    { 22, 23, TransportType::BUS },
    { 22, 23, TransportType::S_BAHN },
    { 22, 34, TransportType::BUS },
    { 22, 34, TransportType::S_BAHN },
    { 22, 35, TransportType::BUS },
    { 22, 65, TransportType::S_BAHN },
    { 23, 37, TransportType::BUS },
    { 23, 67, TransportType::S_BAHN },
    { 24, 37, TransportType::BUS },
    { 24, 38, TransportType::BUS },
    { 25, 38, TransportType::BUS },
    { 25, 39, TransportType::BUS },
    { 26, 27, TransportType::BUS },
    { 26, 39, TransportType::BUS },
    { 27, 28, TransportType::BUS },
    { 27, 40, TransportType::BUS },
    { 28, 41, TransportType::BUS },
    { 29, 41, TransportType::BUS },
    { 29, 41, TransportType::S_BAHN },
    { 29, 42, TransportType::BUS },
    { 29, 42, TransportType::S_BAHN },
    { 29, 55, TransportType::S_BAHN },
    { 30, 42, TransportType::BUS },
    { 31, 43, TransportType::BUS },
    { 31, 44, TransportType::BUS },
    { 32, 33, TransportType::BUS },
    { 32, 44, TransportType::BUS },
    { 32, 45, TransportType::BUS },
    { 33, 46, TransportType::BUS },
    { 34, 46, TransportType::S_BAHN },
    { 34, 47, TransportType::BUS },
    { 34, 48, TransportType::BUS },
    { 34, 63, TransportType::S_BAHN },
    { 35, 36, TransportType::BUS },
    { 35, 48, TransportType::BUS },
    { 35, 65, TransportType::BUS },
    { 36, 37, TransportType::BUS },
    { 36, 49, TransportType::BUS },
    { 37, 50, TransportType::BUS },
    { 38, 50, TransportType::BUS },
    { 38, 51, TransportType::BUS },
    { 39, 51, TransportType::BUS },
    { 39, 52, TransportType::BUS },
    { 40, 41, TransportType::BUS },
    { 40, 52, TransportType::BUS },
    { 40, 53, TransportType::BUS },
    { 41, 52, TransportType::S_BAHN },
    { 41, 54, TransportType::BUS },
    { 41, 87, TransportType::S_BAHN },
    { 42, 56, TransportType::BUS },
    { 42, 72, TransportType::BUS },
    { 42, 72, TransportType::S_BAHN },
    { 43, 57, TransportType::BUS },
    { 44, 58, TransportType::BUS },
    { 45, 46, TransportType::BUS },
    { 45, 58, TransportType::BUS },
    { 45, 59, TransportType::BUS },
    { 45, 60, TransportType::BUS },
    { 46, 47, TransportType::BUS },
    { 46, 58, TransportType::S_BAHN },
    { 46, 61, TransportType::BUS },
    { 46, 74, TransportType::IC },
    { 46, 78, TransportType::S_BAHN },
    { 46, 79, TransportType::IC },
    { 47, 62, TransportType::BUS },
    { 48, 62, TransportType::BUS },
    { 48, 63, TransportType::BUS },
    { 49, 50, TransportType::BUS },
    { 49, 66, TransportType::BUS },
    { 51, 52, TransportType::BUS },
    { 51, 67, TransportType::BUS },
    { 51, 68, TransportType::BUS },
    { 52, 67, TransportType::S_BAHN },
    { 52, 69, TransportType::BUS },
    { 52, 86, TransportType::S_BAHN },
    { 53, 54, TransportType::BUS },
    { 53, 69, TransportType::BUS },
    { 54, 55, TransportType::BUS },
    { 54, 70, TransportType::BUS },
    { 55, 71, TransportType::BUS },
    { 55, 89, TransportType::S_BAHN },
    { 56, 91, TransportType::BUS },
    { 57, 58, TransportType::BUS },
    { 57, 73, TransportType::BUS },
    { 58, 59, TransportType::BUS },
    { 58, 74, TransportType::BUS },
    { 58, 74, TransportType::S_BAHN },
    { 58, 75, TransportType::BUS },
    { 58, 77, TransportType::S_BAHN },
    { 59, 75, TransportType::BUS },
    { 59, 76, TransportType::BUS },
    { 60, 61, TransportType::BUS },
    { 60, 76, TransportType::BUS },
    { 61, 62, TransportType::BUS },
    { 61, 76, TransportType::BUS },
    { 61, 78, TransportType::BUS },
    { 62, 79, TransportType::BUS },
    { 63, 64, TransportType::BUS },
    { 63, 65, TransportType::S_BAHN },
    { 63, 79, TransportType::BUS },
    { 63, 79, TransportType::S_BAHN },
    { 63, 80, TransportType::BUS },
    { 63, 100, TransportType::S_BAHN },
    { 64, 65, TransportType::BUS },
    { 64, 81, TransportType::BUS },
    { 65, 66, TransportType::BUS },
    { 65, 67, TransportType::S_BAHN },
    { 65, 82, TransportType::BUS },
    { 65, 82, TransportType::S_BAHN },
    { 66, 67, TransportType::BUS },
    { 66, 82, TransportType::BUS },
    { 67, 68, TransportType::BUS },
    { 67, 79, TransportType::IC },
    { 67, 82, TransportType::S_BAHN },
    { 67, 84, TransportType::BUS },
    { 67, 89, TransportType::IC },
    { 67, 102, TransportType::S_BAHN },
    { 67, 111, TransportType::IC },
    { 68, 69, TransportType::BUS },
    { 68, 85, TransportType::BUS },
    { 69, 86, TransportType::BUS },
    { 70, 71, TransportType::BUS },
    { 70, 87, TransportType::BUS },
    { 71, 72, TransportType::BUS },
    { 71, 89, TransportType::BUS },
    { 72, 90, TransportType::BUS },
    { 72, 91, TransportType::BUS },
    { 72, 105, TransportType::S_BAHN },
    { 72, 107, TransportType::S_BAHN },
    { 73, 74, TransportType::BUS },
    { 73, 92, TransportType::BUS },
    { 74, 75, TransportType::BUS },
    { 74, 92, TransportType::BUS },
    { 74, 94, TransportType::S_BAHN },
    { 75, 94, TransportType::BUS },
    { 76, 77, TransportType::BUS },
    { 77, 78, TransportType::BUS },
    { 77, 78, TransportType::S_BAHN },
    { 77, 94, TransportType::S_BAHN },
    { 77, 95, TransportType::BUS },
    { 77, 96, TransportType::BUS },
    { 77, 124, TransportType::S_BAHN },
    { 78, 79, TransportType::BUS },
    { 78, 79, TransportType::S_BAHN },
    { 78, 97, TransportType::BUS },
    { 79, 93, TransportType::IC },
    { 79, 98, TransportType::BUS },
    { 79, 111, TransportType::IC },
    { 80, 99, TransportType::BUS },
    { 80, 100, TransportType::BUS },
    { 81, 82, TransportType::BUS },
    { 81, 100, TransportType::BUS },
    { 82, 100, TransportType::S_BAHN },
    { 82, 101, TransportType::BUS },
    { 82, 140, TransportType::S_BAHN },
    { 83, 101, TransportType::BUS },
    { 83, 102, TransportType::BUS },
    { 84, 85, TransportType::BUS },
    { 85, 103, TransportType::BUS },
    { 86, 87, TransportType::S_BAHN },
    { 86, 102, TransportType::S_BAHN },
    { 86, 103, TransportType::BUS },
    { 86, 104, TransportType::BUS },
    { 86, 116, TransportType::S_BAHN },
    { 87, 88, TransportType::BUS },
    { 87, 105, TransportType::S_BAHN },
    { 88, 89, TransportType::BUS },
    { 88, 117, TransportType::BUS },
    { 89, 105, TransportType::BUS },
    { 89, 105, TransportType::S_BAHN },
    { 89, 128, TransportType::IC },
    { 89, 140, TransportType::IC },
    { 90, 91, TransportType::BUS },
    { 90, 105, TransportType::BUS },
    { 91, 105, TransportType::BUS },
    { 91, 107, TransportType::BUS },
    { 92, 93, TransportType::BUS },
    { 93, 94, TransportType::BUS },
    { 93, 94, TransportType::S_BAHN },
    { 94, 95, TransportType::BUS },
    { 95, 122, TransportType::BUS },
    { 96, 97, TransportType::BUS },
    { 96, 109, TransportType::BUS },
    { 97, 98, TransportType::BUS },
    { 97, 109, TransportType::BUS },
    { 98, 99, TransportType::BUS },
    { 98, 110, TransportType::BUS },
    { 99, 110, TransportType::BUS },
    { 99, 112, TransportType::BUS },
    { 100, 101, TransportType::BUS },
    { 100, 111, TransportType::S_BAHN },
    { 100, 112, TransportType::BUS },
    { 100, 113, TransportType::BUS },
    { 101, 114, TransportType::BUS },
    { 102, 103, TransportType::BUS },
    { 102, 115, TransportType::BUS },
    { 102, 127, TransportType::S_BAHN },
    { 104, 116, TransportType::BUS },
    { 105, 106, TransportType::BUS },
    { 105, 107, TransportType::S_BAHN },
    { 105, 108, TransportType::BUS },
    { 105, 108, TransportType::S_BAHN },
    { 106, 107, TransportType::BUS },
    { 107, 119, TransportType::BUS },
    { 107, 161, TransportType::S_BAHN },
    { 108, 115, TransportType::GA },
    { 108, 116, TransportType::S_BAHN },
    { 108, 117, TransportType::BUS },
    { 108, 119, TransportType::BUS },
    { 108, 135, TransportType::S_BAHN },
    { 109, 110, TransportType::BUS },
    { 109, 124, TransportType::BUS },
    { 110, 111, TransportType::BUS },
    { 111, 112, TransportType::BUS },
    { 111, 124, TransportType::BUS },
    { 111, 124, TransportType::S_BAHN },
    { 111, 153, TransportType::IC },
    { 111, 163, TransportType::IC },
    { 112, 125, TransportType::BUS },
    { 113, 114, TransportType::BUS },
    { 113, 125, TransportType::BUS },
    { 114, 115, TransportType::BUS },
    { 114, 126, TransportType::BUS },
    { 114, 131, TransportType::BUS },
    { 114, 132, TransportType::BUS },
    { 115, 126, TransportType::BUS },
    { 115, 127, TransportType::BUS },
    { 115, 157, TransportType::GA },
    { 116, 117, TransportType::BUS },
    { 116, 118, TransportType::BUS },
    { 116, 127, TransportType::BUS },
    { 116, 127, TransportType::S_BAHN },
    { 116, 142, TransportType::S_BAHN },
    { 117, 129, TransportType::BUS },
    { 118, 129, TransportType::BUS },
    { 118, 134, TransportType::BUS },
    { 118, 142, TransportType::BUS },
    { 119, 136, TransportType::BUS },
    { 120, 121, TransportType::BUS },
    { 120, 144, TransportType::BUS },
    { 121, 122, TransportType::BUS },
    { 121, 145, TransportType::BUS },
    { 122, 123, TransportType::BUS },
    { 122, 123, TransportType::S_BAHN },
    { 122, 144, TransportType::S_BAHN },
    { 122, 146, TransportType::BUS },
    { 123, 124, TransportType::BUS },
    { 123, 124, TransportType::S_BAHN },
    { 123, 137, TransportType::BUS },
    { 123, 144, TransportType::S_BAHN },
    { 123, 148, TransportType::BUS },
    { 123, 149, TransportType::BUS },
    { 123, 165, TransportType::S_BAHN },
    { 124, 130, TransportType::BUS },
    { 124, 138, TransportType::BUS },
    { 124, 153, TransportType::S_BAHN },
    { 125, 131, TransportType::BUS },
    { 126, 127, TransportType::BUS },
    { 126, 140, TransportType::BUS },
    { 127, 133, TransportType::BUS },
    { 127, 133, TransportType::S_BAHN },
    { 127, 134, TransportType::BUS },
    { 128, 185, TransportType::IC },
    { 128, 187, TransportType::S_BAHN },
    { 128, 188, TransportType::BUS },
    { 128, 199, TransportType::S_BAHN },
    { 129, 135, TransportType::BUS },
    { 129, 142, TransportType::BUS },
    { 129, 143, TransportType::BUS },
    { 130, 131, TransportType::BUS },
    { 130, 139, TransportType::BUS },
    { 132, 140, TransportType::BUS },
    { 133, 140, TransportType::BUS },
    { 133, 140, TransportType::S_BAHN },
    { 133, 141, TransportType::BUS },
    { 133, 157, TransportType::S_BAHN },
    { 134, 141, TransportType::BUS },
    { 134, 142, TransportType::BUS },
    { 135, 128, TransportType::S_BAHN },
    { 135, 136, TransportType::BUS },
    { 135, 143, TransportType::BUS },
    { 135, 161, TransportType::BUS },
    { 135, 161, TransportType::S_BAHN },
    { 136, 162, TransportType::BUS },
    { 137, 147, TransportType::BUS },
    { 138, 150, TransportType::BUS },
    { 138, 152, TransportType::BUS },
    { 139, 140, TransportType::BUS },
    { 139, 153, TransportType::BUS },
    { 139, 154, TransportType::BUS },
    { 140, 128, TransportType::IC },
    { 140, 153, TransportType::IC },
    { 140, 154, TransportType::BUS },
    { 140, 154, TransportType::S_BAHN },
    { 140, 156, TransportType::BUS },
    { 140, 156, TransportType::S_BAHN },
    { 141, 142, TransportType::BUS },
    { 141, 158, TransportType::BUS },
    { 142, 128, TransportType::BUS },
    { 142, 128, TransportType::S_BAHN },
    { 142, 143, TransportType::BUS },
    { 142, 157, TransportType::S_BAHN },
    { 142, 158, TransportType::BUS },
    { 143, 128, TransportType::BUS },
    { 143, 160, TransportType::BUS },
    { 144, 145, TransportType::BUS },
    { 144, 163, TransportType::S_BAHN },
    { 144, 177, TransportType::BUS },
    { 145, 146, TransportType::BUS },
    { 146, 147, TransportType::BUS },
    { 146, 163, TransportType::BUS },
    { 147, 164, TransportType::BUS },
    { 148, 149, TransportType::BUS },
    { 148, 164, TransportType::BUS },
    { 149, 150, TransportType::BUS },
    { 149, 165, TransportType::BUS },
    { 150, 151, TransportType::BUS },
    { 151, 152, TransportType::BUS },
    { 151, 165, TransportType::BUS },
    { 151, 166, TransportType::BUS },
    { 152, 153, TransportType::BUS },
    { 153, 154, TransportType::BUS },
    { 153, 154, TransportType::S_BAHN },
    { 153, 163, TransportType::IC },
    { 153, 166, TransportType::BUS },
    { 153, 167, TransportType::BUS },
    { 153, 180, TransportType::S_BAHN },
    { 153, 184, TransportType::S_BAHN },
    { 153, 185, TransportType::IC },
    { 154, 155, TransportType::BUS },
    { 154, 156, TransportType::S_BAHN },
    { 155, 156, TransportType::BUS },
    { 155, 167, TransportType::BUS },
    { 155, 168, TransportType::BUS },
    { 156, 157, TransportType::BUS },
    { 156, 157, TransportType::S_BAHN },
    { 156, 169, TransportType::BUS },
    { 156, 184, TransportType::S_BAHN },
    { 157, 158, TransportType::BUS },
    { 157, 170, TransportType::BUS },
    { 157, 185, TransportType::S_BAHN },
    { 157, 194, TransportType::GA },
    { 158, 159, TransportType::BUS },
    { 159, 170, TransportType::BUS },
    { 159, 172, TransportType::BUS },
    { 159, 186, TransportType::BUS },
    { 159, 198, TransportType::BUS },
    { 160, 128, TransportType::BUS },
    { 160, 161, TransportType::BUS },
    { 160, 173, TransportType::BUS },
    { 161, 128, TransportType::S_BAHN },
    { 161, 174, TransportType::BUS },
    { 161, 199, TransportType::S_BAHN },
    { 162, 175, TransportType::BUS },
    { 163, 176, TransportType::S_BAHN },
    { 163, 177, TransportType::BUS },
    { 163, 191, TransportType::S_BAHN },
    { 164, 178, TransportType::BUS },
    { 164, 179, TransportType::BUS },
    { 165, 179, TransportType::BUS },
    { 165, 180, TransportType::BUS },
    { 165, 180, TransportType::S_BAHN },
    { 165, 191, TransportType::S_BAHN },
    { 166, 181, TransportType::BUS },
    { 166, 183, TransportType::BUS },
    { 167, 168, TransportType::BUS },
    { 167, 183, TransportType::BUS },
    { 168, 184, TransportType::BUS },
    { 169, 184, TransportType::BUS },
    { 170, 185, TransportType::BUS },
    { 171, 173, TransportType::BUS },
    { 171, 175, TransportType::BUS },
    { 171, 199, TransportType::BUS },
    { 172, 128, TransportType::BUS },
    { 172, 187, TransportType::BUS },
    { 173, 174, TransportType::BUS },
    { 173, 188, TransportType::BUS },
    { 174, 175, TransportType::BUS },
    { 176, 177, TransportType::BUS },
    { 176, 189, TransportType::BUS },
    { 176, 190, TransportType::S_BAHN },
    { 178, 189, TransportType::BUS },
    { 178, 191, TransportType::BUS },
    { 179, 191, TransportType::BUS },
    { 180, 181, TransportType::BUS },
    { 180, 184, TransportType::S_BAHN },
    { 180, 190, TransportType::S_BAHN },
    { 180, 193, TransportType::BUS },
    { 181, 182, TransportType::BUS },
    { 181, 193, TransportType::BUS },
    { 182, 183, TransportType::BUS },
    { 182, 195, TransportType::BUS },
    { 183, 196, TransportType::BUS },
    { 184, 185, TransportType::BUS },
    { 184, 185, TransportType::S_BAHN },
    { 184, 196, TransportType::BUS },
    { 184, 197, TransportType::BUS },
    { 185, 186, TransportType::BUS },
    { 185, 187, TransportType::S_BAHN },
    { 185, 199, TransportType::S_BAHN },
    { 186, 198, TransportType::BUS },
    { 187, 188, TransportType::BUS },
    { 187, 198, TransportType::BUS },
    { 187, 199, TransportType::S_BAHN },
    { 188, 199, TransportType::BUS },
    { 189, 190, TransportType::BUS },
    { 190, 191, TransportType::BUS },
    { 190, 191, TransportType::S_BAHN },
    { 190, 192, TransportType::BUS },
    { 191, 192, TransportType::BUS },
    { 192, 194, TransportType::BUS },
    { 193, 194, TransportType::BUS },
    { 194, 195, TransportType::BUS },
    { 195, 197, TransportType::BUS },
    { 196, 197, TransportType::BUS },
    { 198, 199, TransportType::BUS },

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
    """
    Parses node data from either:
    1. Raw text format: "1 317 78"
    2. C++ Struct format: "{ ImVec2(317.0f, 78.0f), 1, ... }"
    """
    p_pos = {}
    p_names = {}
    nodes_found = []

    # 1. Try parsing as Raw Text first (e.g. "1 317 78")
    # Split by lines and check if lines look like "int int int"
    lines = raw_data.strip().split('\n')
    raw_match_count = 0

    for line in lines:
        parts = line.strip().split()
        # Expect at least 3 parts: ID X Y
        if len(parts) >= 3 and parts[0].isdigit():
            try:
                # Check if 2nd and 3rd parts are numbers
                float(parts[1])
                float(parts[2])

                nid = int(parts[0])
                x = float(parts[1]) * scale
                y = float(parts[2]) * scale

                p_pos[nid] = [x, y]
                p_names[nid] = str(nid)
                nodes_found.append(nid)
                raw_match_count += 1
            except ValueError:
                continue

    # 2. If raw parsing found nothing, try Regex for C++ structs
    if raw_match_count == 0:
        print("Raw parsing failed, trying C++ Regex...")
        # Regex for: { ImVec2(317.0f, 78.0f), 1, ... }
        # Matches: Group 1=X, Group 2=Y, Group 3=ID
        pattern = re.compile(r'ImVec2\s*\(\s*([\d\.]+)[f]?\s*,\s*([\d\.]+)[f]?\s*\)\s*,\s*(\d+)')

        matches = pattern.findall(raw_data)
        for match in matches:
            x = float(match[0]) * scale
            y = float(match[1]) * scale
            nid = int(match[2])

            p_pos[nid] = [x, y]
            p_names[nid] = str(nid)
            nodes_found.append(nid)

    print(f"Loaded {len(nodes_found)} nodes.")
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
                self.pil_bg = pil_image.copy()
                self.width,self.height = pil_image.size# Store for PNG Export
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
            img = Image.new("RGBA", (self.width, self.height), (200, 200, 200, 255))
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
                w = 3 if t in ['ic', 's_bahn'] else 2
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
