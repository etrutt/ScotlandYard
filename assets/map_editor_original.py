import tkinter as tk
from tkinter import messagebox, filedialog
import math
import os

# Check for Pillow
try:
    from PIL import Image, ImageTk, ImageDraw, ImageFont
except ImportError:
    print("CRITICAL ERROR: 'Pillow' library is not installed.")
    print("Please run: pip install Pillow")
    exit(1)

# ================= CONFIGURATION =================

# PATHS
INPUT_EDGE_FILE = "scotmap.txt"       # Reads edges from here
IMAGE_FILE = "map_large.png" # Background image
CPP_OUTPUT_FILE = "assets/original_map_data.cpp" # C++ Output

# VISUAL SETTINGS
CANVAS_WIDTH = 2700
CANVAS_HEIGHT = 2000
DEFAULT_COLOR = "#000000"

# COLORS MAPPING
COLORS = {
    "taxi": "#FFFFFF",
    "bus": "#FFD700",       # Yellow
    "s_bahn": "#00AA00",    # Green
    "ic": "#FF0000",        # Red
    "ga": "#000000",        # Black
    "halbtax": "#00CCFF"    # Blue
}

# ================= HARDCODED NODE POSITIONS =================
# (Edges will be loaded from file, Nodes from here)
ORIGINAL_NODES_DATA = """199
1 317 78
2 781 42
3 1083 49
4 1267 37
5 1995 58
6 2224 58
7 2443 73
8 213 185
9 402 189
10 932 176
11 1071 201
12 1184 177
13 1397 169
14 1613 124
15 1831 104
16 2039 182
17 2427 250
18 110 270
19 288 288
20 500 235
21 725 325
22 1081 361
23 1252 271
24 1522 281
25 1641 311
26 1815 178
27 1845 282
28 1923 243
29 2221 305
30 2505 290
31 188 350
32 441 410
33 626 377
34 948 412
35 1135 457
36 1212 469
37 1326 368
38 1577 376
39 1693 357
40 1892 442
41 1977 404
42 2434 406
43 67 444
44 319 496
45 505 525
46 659 479
47 782 444
48 981 536
49 1277 542
50 1400 465
51 1649 488
52 1775 456
53 1912 534
54 2008 502
55 2227 500
56 2517 526
57 152 541
58 395 570
59 440 628
60 539 614
61 706 638
62 791 609
63 1003 714
64 1132 692
65 1265 667
66 1345 647
67 1493 621
68 1666 586
69 1826 575
70 2015 607
71 2198 609
72 2384 630
73 149 642
74 233 740
75 356 706
76 509 703
77 611 790
78 741 766
79 831 750
80 1038 793
81 1224 820
82 1294 777
83 1461 745
84 1578 698
85 1676 664
86 1849 728
87 2029 776
88 2114 792
89 2186 731
90 2308 734
91 2489 740
92 85 834
93 95 900
94 248 869
95 328 852
96 708 900
97 772 881
98 879 843
99 987 855
100 1159 914
101 1332 849
102 1558 762
103 1702 740
104 1850 812
105 2257 846
106 2410 869
107 2526 873
108 2217 1016
109 813 1034
110 939 918
111 1014 1002
112 1059 974
113 1232 985
114 1354 942
115 1555 882
116 1852 983
117 2056 1060
118 1855 1104
119 2473 1141
120 78 1216
121 168 1221
122 291 1214
123 609 1207
124 787 1164
125 1118 1058
126 1439 1004
127 1675 1059
128 1973 1406
129 2041 1129
130 1062 1178
131 1160 1111
132 1362 1107
133 1582 1215
134 1744 1160
135 2118 1198
136 2412 1311
137 497 1310
138 844 1240
139 1050 1254
140 1358 1228
141 1643 1253
142 1852 1294
143 2042 1268
144 111 1437
145 198 1429
146 320 1420
147 410 1399
148 538 1380
149 645 1365
150 765 1317
151 825 1381
152 910 1321
153 958 1392
154 1172 1345
155 1244 1438
156 1385 1440
157 1511 1449
158 1711 1365
159 1719 1643
160 2128 1440
161 2294 1420
162 2530 1426
163 308 1488
164 436 1487
165 675 1525
166 925 1470
167 1121 1508
168 1192 1559
169 1381 1537
170 1492 1552
171 2245 1820
172 1910 1541
173 2170 1620
174 2387 1555
175 2503 1647
176 71 1611
177 176 1588
178 362 1574
179 582 1595
180 719 1624
181 863 1584
182 931 1604
183 1061 1547
184 1307 1647
185 1450 1747
186 1609 1713
187 1843 1658
188 2074 1662
189 179 1759
190 289 1824
191 437 1705
192 471 1857
193 818 1718
194 859 1767
195 965 1760
196 1116 1681
197 1137 1785
198 1714 1873
199 2101 1858"""

# ================= EDITOR CLASS =================

class MapEditor:
    def __init__(self, root):
        self.root = root
        self.root.title("Scotland Yard Editor - Original")

        # Data Structures
        self.nodes = {} # id -> (x, y)
        self.edges = [] # (u, v, type)

        self.selected_node = None
        self.panning = False
        self.pan_start = {"x": 0, "y": 0}
        self.zoom_scale = 1.0
        self.offset_x = 0
        self.offset_y = 0

        # UI Setup
        self.setup_ui()

        # Load Data
        self.load_nodes_from_memory()
        self.load_edges_from_file(INPUT_EDGE_FILE)

    def setup_ui(self):
        # Top Toolbar
        toolbar = tk.Frame(self.root, bd=1, relief=tk.RAISED)
        toolbar.pack(side=tk.TOP, fill=tk.X)

        tk.Button(toolbar, text="Export C++", command=self.export_cpp).pack(side=tk.LEFT, padx=2, pady=2)
        tk.Button(toolbar, text="Reload Edges", command=lambda: self.load_edges_from_file(INPUT_EDGE_FILE)).pack(side=tk.LEFT, padx=2, pady=2)

        # Status Bar
        self.status_var = tk.StringVar()
        self.status_var.set("Ready")
        tk.Label(self.root, textvariable=self.status_var, bd=1, relief=tk.SUNKEN, anchor=tk.W).pack(side=tk.BOTTOM, fill=tk.X)

        # Canvas
        self.canvas = tk.Canvas(self.root, bg="#888888", width=1200, height=800)
        self.canvas.pack(fill=tk.BOTH, expand=True)

        # Background Image Logic
        self.load_background()

        # Event Bindings
        self.canvas.bind("<ButtonPress-1>", self.on_left_down)
        self.canvas.bind("<B1-Motion>", self.on_left_drag)
        self.canvas.bind("<ButtonRelease-1>", self.on_left_up)
        self.canvas.bind("<ButtonPress-3>", self.on_right_down)
        self.canvas.bind("<B3-Motion>", self.on_right_drag)
        self.canvas.bind("<MouseWheel>", self.on_zoom)
        self.canvas.bind("<Button-4>", self.on_zoom)
        self.canvas.bind("<Button-5>", self.on_zoom)

    def load_background(self):
        # Debugging path
        abs_path = os.path.abspath(IMAGE_FILE)
        print(f"Attempting to load background from: {abs_path}")

        if os.path.exists(IMAGE_FILE):
            try:
                pil_img = Image.open(IMAGE_FILE)
                pil_img.thumbnail((CANVAS_WIDTH, CANVAS_HEIGHT))
                self.bg_image_ref = ImageTk.PhotoImage(pil_img)
                self.canvas.create_image(0, 0, image=self.bg_image_ref, anchor=tk.NW, tags="background")
                self.status_var.set(f"Background Loaded: {IMAGE_FILE}")
            except Exception as e:
                print(f"Error loading image: {e}")
                self.status_var.set("Error loading background image")
        else:
            print(f"Background image not found at {IMAGE_FILE}")
            self.status_var.set(f"Background NOT FOUND at {IMAGE_FILE}")

    # ================= DATA LOADING =================

    def load_nodes_from_memory(self):
        print("Loading nodes from hardcoded data...")
        lines = ORIGINAL_NODES_DATA.strip().split('\n')
        # Skip header if it exists
        if len(lines) > 0 and len(lines[0].split()) < 3:
            lines = lines[1:]

        count = 0
        for line in lines:
            parts = line.strip().split()
            if len(parts) >= 3:
                try:
                    nid = int(parts[0])
                    x = float(parts[1])
                    y = float(parts[2])
                    self.nodes[nid] = (x, y)
                    count += 1
                except ValueError:
                    pass
        print(f"Loaded {count} nodes.")

    def load_edges_from_file(self, filename):
        print(f"Loading edges from {filename}...")
        self.edges = []
        if not os.path.exists(filename):
            messagebox.showerror("Error", f"Edge file not found: {filename}")
            return

        try:
            with open(filename, 'r') as f:
                lines = f.readlines()

            # Skip header "199 470" if exists
            if len(lines) > 0:
                header = lines[0].split()
                if len(header) == 2 and header[0].isdigit():
                    lines = lines[1:]

            count = 0
            for line in lines:
                parts = line.strip().split()
                if len(parts) >= 3:
                    try:
                        u = int(parts[0])
                        v = int(parts[1])
                        t = parts[2].lower()
                        self.edges.append((u, v, t))
                        count += 1
                    except ValueError:
                        pass
            print(f"Loaded {count} edges.")
            self.redraw()
            self.status_var.set(f"Loaded {len(self.nodes)} nodes, {count} edges")
        except Exception as e:
            messagebox.showerror("Error", str(e))

    # ================= EXPORT C++ =================

    def export_cpp(self):
        try:
            with open(CPP_OUTPUT_FILE, 'w') as f:
                f.write("#include <vector>\n")
                f.write('#include "map_graph.hpp"\n\n')
                f.write("// Auto-generated by map_editor.py\n")
                f.write("static const std::vector<Node> kOriginalNodePositions = {\n")

                sorted_ids = sorted(self.nodes.keys())
                lines = []
                for nid in sorted_ids:
                    x, y = self.nodes[nid]
                    # Writing format: {id, x, y}
                    lines.append(f"    {{{nid}, {int(x)}, {int(y)}}}")

                f.write(",\n".join(lines))
                f.write("\n};\n")

            messagebox.showinfo("Success", f"Exported C++ data to {CPP_OUTPUT_FILE}")
        except Exception as e:
            messagebox.showerror("Error", f"Failed to export C++: {str(e)}")

    # ================= INTERACTION & REDRAW =================

    def redraw(self):
        self.canvas.delete("all")

        # Background
        if hasattr(self, 'bg_image_ref'):
            self.canvas.create_image(self.offset_x, self.offset_y, image=self.bg_image_ref, anchor=tk.NW)

        # Edges
        for u, v, t in self.edges:
            if u in self.nodes and v in self.nodes:
                x1, y1 = self.transform(self.nodes[u])
                x2, y2 = self.transform(self.nodes[v])
                col = COLORS.get(t, "black")
                w = 2 * self.zoom_scale
                self.canvas.create_line(x1, y1, x2, y2, fill=col, width=w)

        # Nodes
        for n, (nx, ny) in self.nodes.items():
            x, y = self.transform((nx, ny))
            r = 10 * self.zoom_scale
            fill_col = "white"
            if n == self.selected_node: fill_col = "cyan"

            self.canvas.create_oval(x-r, y-r, x+r, y+r, fill=fill_col, outline="black")
            self.canvas.create_text(x, y, text=str(n), font=("Arial", int(10*self.zoom_scale)))

    def transform(self, point):
        x, y = point
        return (x * self.zoom_scale) + self.offset_x, (y * self.zoom_scale) + self.offset_y

    def inverse_transform(self, point):
        sx, sy = point
        return (sx - self.offset_x) / self.zoom_scale, (sy - self.offset_y) / self.zoom_scale

    def get_node_at(self, sx, sy):
        for n, (nx, ny) in self.nodes.items():
            tx, ty = self.transform((nx, ny))
            if math.hypot(tx - sx, ty - sy) < 15 * self.zoom_scale:
                return n
        return None

    # ================= INPUT HANDLERS =================

    def on_left_down(self, event):
        item = self.get_node_at(event.x, event.y)
        if item:
            self.selected_node = item
            self.status_var.set(f"Selected Node: {item}")
        else:
            self.selected_node = None
        self.redraw()

    def on_left_drag(self, event):
        if self.selected_node:
            wx, wy = self.inverse_transform((event.x, event.y))
            self.nodes[self.selected_node] = (wx, wy)
            self.redraw()

    def on_left_up(self, event):
        self.selected_node = None

    def on_right_down(self, event):
        self.panning = True
        self.pan_start["x"] = event.x
        self.pan_start["y"] = event.y

    def on_right_drag(self, event):
        if self.panning:
            dx = event.x - self.pan_start["x"]
            dy = event.y - self.pan_start["y"]
            self.offset_x += dx
            self.offset_y += dy
            self.pan_start["x"] = event.x
            self.pan_start["y"] = event.y
            self.redraw()

    def on_zoom(self, event):
        scale = 1.1
        if event.num == 5 or event.delta < 0:
            self.zoom_scale /= scale
        else:
            self.zoom_scale *= scale
        self.redraw()

if __name__ == "__main__":
    root = tk.Tk()
    app = MapEditor(root)
    root.mainloop()
