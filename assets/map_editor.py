import tkinter as tk
from tkinter import Menu
import math
import re
import os

# Check for Pillow
try:
    from PIL import Image, ImageTk
except ImportError:
    print("CRITICAL ERROR: 'Pillow' library is not installed.")
    print("Please run: pip install Pillow")
    exit(1)

# ================= CONFIGURATION =================
IMAGE_FILE = "switzerland.png"
OUTPUT_FILE = "game_board_data.cpp"

# PHYSICS CONSTANTS
PHYSICS_REPULSION = 200000.0
PHYSICS_SPRING_K = 0.08
PHYSICS_ANCHOR_K = 0.1
PHYSICS_DAMPING = 0.85
PHYSICS_DT = 0.4

# Visual colors
COLORS = {
    "taxi": "#FFFFFF",         # White
    "bus": "#00FFFF",          # Cyan
    "underground": "#FF0000",  # Red
    "s_bahn": "#FFCC00",       # Yellow
    "ic": "#FF0000",           # Red
    "ga": "#00CC00",           # Green
    "halbtax": "#00CCFF"       # Blue
}
DEFAULT_COLOR = "#000000"

# C++ Enum mapping
CPP_ENUM_MAP = {
    "taxi": "TransportType::TAXI",
    "bus": "TransportType::BUS",
    "underground": "TransportType::UNDERGROUND",
    "s_bahn": "TransportType::S_BAHN",
    "ic": "TransportType::IC",
    "ga": "TransportType::GA",
    "halbtax": "TransportType::HALBTAX"
}

# STARTING POSITIONS
PREDEFINED_POSITIONS = {
    1: [456.0, 251.0], 2: [596.0, 214.0], 3: [665.0, 195.0], 4: [753.0, 190.0],
    5: [987.0, 180.0], 6: [1051.0, 230.0], 7: [1085.0, 218.0], 8: [408.0, 246.0],
    9: [507.0, 256.0], 10: [611.0, 252.0], 11: [641.0, 224.0], 12: [694.0, 214.0],
    13: [799.0, 220.0], 14: [853.0, 164.0], 15: [907.0, 162.0], 16: [1019.0, 216.0],
    17: [1092.0, 249.0], 18: [350.0, 362.0], 19: [423.0, 278.0], 20: [556.0, 239.0],
    21: [535.0, 282.0], 22: [675.0, 284.0], 23: [728.0, 243.0], 24: [823.0, 252.0],
    25: [867.0, 264.0], 26: [897.0, 215.0], 27: [946.0, 255.0], 28: [1003.0, 250.0],
    29: [1044.0, 270.0], 30: [1086.0, 284.0], 31: [350.0, 391.0], 32: [408.0, 302.0],
    33: [484.0, 291.0], 34: [601.0, 294.0], 35: [677.0, 322.0], 36: [706.0, 326.0],
    37: [752.0, 283.0], 38: [846.0, 290.0], 39: [889.0, 280.0], 40: [962.0, 310.0],
    41: [994.0, 300.0], 42: [1061.0, 312.0], 43: [268.0, 422.0], 44: [395.0, 340.0],
    45: [459.0, 372.0], 46: [495.0, 329.0], 47: [560.0, 334.0], 48: [620.0, 352.0],
    49: [728.0, 354.0], 50: [775.0, 322.0], 51: [868.0, 330.0], 52: [916.0, 316.0],
    53: [971.0, 348.0], 54: [1007.0, 337.0], 55: [1024.0, 322.0], 56: [1153.0, 412.0],
    57: [313.0, 428.0], 58: [423.0, 368.0], 59: [458.0, 405.0], 60: [500.0, 374.0],
    61: [523.0, 399.0], 62: [576.0, 357.0], 63: [626.0, 420.0], 64: [674.0, 411.0],
    65: [678.0, 365.0], 66: [737.0, 395.0], 67: [818.0, 369.0], 68: [877.0, 369.0],
    69: [937.0, 365.0], 70: [1013.0, 378.0], 71: [1079.0, 378.0], 72: [1110.0, 390.0],
    73: [266.0, 454.0], 74: [308.0, 450.0], 75: [377.0, 408.0], 76: [451.0, 444.0],
    77: [468.0, 489.0], 78: [541.0, 419.0], 79: [585.0, 416.0], 80: [641.0, 447.0],
    81: [707.0, 458.0], 82: [731.0, 441.0], 83: [790.0, 415.0], 84: [848.0, 402.0],
    85: [880.0, 397.0], 86: [947.0, 422.0], 87: [1017.0, 439.0], 88: [1048.0, 447.0],
    89: [1074.0, 424.0], 90: [1098.0, 444.0], 91: [1153.0, 466.0], 92: [262.0, 503.0],
    93: [296.0, 519.0], 94: [372.0, 479.0], 95: [424.0, 515.0], 96: [509.0, 494.0],
    97: [539.0, 483.0], 98: [579.0, 469.0], 99: [617.0, 475.0], 100: [685.0, 494.0],
    101: [754.0, 468.0], 102: [836.0, 433.0], 103: [891.0, 427.0], 104: [903.0, 449.0],
    105: [1125.0, 519.0], 106: [1183.0, 482.0], 107: [1293.0, 467.0], 108: [1085.0, 535.0],
    109: [555.0, 542.0], 110: [600.0, 497.0], 111: [600.0, 546.0], 112: [647.0, 520.0],
    113: [712.0, 520.0], 114: [761.0, 505.0], 115: [796.0, 456.0], 116: [954.0, 471.0],
    117: [998.0, 516.0], 118: [894.0, 473.0], 119: [1189.0, 549.0], 120: [172.0, 569.0],
    121: [226.0, 532.0], 122: [345.0, 548.0], 123: [469.0, 539.0], 124: [513.0, 544.0],
    125: [667.0, 552.0], 126: [796.0, 531.0], 127: [847.0, 498.0], 128: [933.0, 603.0],
    129: [941.0, 527.0], 130: [615.0, 564.0], 131: [684.0, 574.0], 132: [730.0, 564.0],
    133: [871.0, 615.0], 134: [883.0, 518.0], 135: [1031.0, 540.0], 136: [1094.0, 564.0],
    137: [416.0, 578.0], 138: [580.0, 604.0], 139: [635.0, 596.0], 140: [770.0, 562.0],
    141: [866.0, 574.0], 142: [911.0, 543.0], 143: [967.0, 546.0], 144: [177.0, 680.0],
    145: [210.0, 584.0], 146: [387.0, 564.0], 147: [419.0, 651.0], 148: [433.0, 610.0],
    149: [511.0, 586.0], 150: [529.0, 608.0], 151: [559.0, 677.0], 152: [591.0, 652.0],
    153: [627.0, 630.0], 154: [673.0, 596.0], 155: [742.0, 594.0], 156: [794.0, 602.0],
    157: [801.0, 644.0], 158: [905.0, 638.0], 159: [877.0, 719.0], 160: [1077.0, 605.0],
    161: [1061.0, 573.0], 162: [1206.0, 572.0], 163: [381.0, 668.0], 164: [495.0, 638.0],
    165: [523.0, 673.0], 166: [604.0, 682.0], 167: [669.0, 622.0], 168: [663.0, 671.0],
    169: [709.0, 644.0], 170: [879.0, 675.0], 171: [1219.0, 654.0], 172: [923.0, 705.0],
    173: [1086.0, 645.0], 174: [1127.0, 622.0], 175: [1170.0, 606.0], 176: [342.0, 644.0],
    177: [370.0, 594.0], 178: [429.0, 671.0], 179: [490.0, 673.0], 180: [481.0, 735.0],
    181: [558.0, 700.0], 182: [568.0, 737.0], 183: [606.0, 698.0], 184: [651.0, 727.0],
    185: [801.0, 675.0], 186: [886.0, 779.0], 187: [959.0, 637.0], 188: [1002.0, 639.0],
    189: [358.0, 713.0], 190: [386.0, 739.0], 191: [470.0, 700.0], 192: [407.0, 774.0],
    193: [521.0, 738.0], 194: [462.0, 797.0], 195: [556.0, 769.0], 196: [605.0, 733.0],
    197: [603.0, 779.0], 198: [968.0, 675.0], 199: [924.0, 803.0]
}

RAW_DATA = """
199 470
1 8 bus1 9 bus1 58 s_bahn1 46 s_bahn1 46 ic2 20 bus2 10 bus3 11 bus3 12 bus3 4 bus3 22 s_bahn3 23 s_bahn4 13 bus5 15 bus5 16 bus6 29 bus6 7 bus7 17 bus7 42 s_bahn8 18 bus8 19 bus9 19 bus9 20 bus10 11 bus10 21 bus10 34 bus11 22 bus12 23 bus13 23 bus13 14 bus13 24 bus13 23 s_bahn13 14 s_bahn13 52 s_bahn13 46 ic13 67 ic13 89 ic14 15 bus14 25 bus14 15 s_bahn15 16 bus15 26 bus15 28 bus15 41 s_bahn15 29 s_bahn16 28 bus16 29 bus17 29 bus17 30 bus18 31 bus18 43 bus19 32 bus20 33 bus21 33 bus22 34 bus22 23 bus22 35 bus22 34 s_bahn22 23 s_bahn22 65 s_bahn23 37 bus23 67 s_bahn24 37 bus24 38 bus25 38 bus25 39 bus26 39 bus26 27 bus27 28 bus27 40 bus28 41 bus29 41 bus29 42 bus29 41 s_bahn29 42 s_bahn29 55 s_bahn30 42 bus31 43 bus31 44 bus32 44 bus32 33 bus32 45 bus33 46 bus34 47 bus34 48 bus34 46 s_bahn34 63 s_bahn35 36 bus35 48 bus35 65 bus36 37 bus36 49 bus37 50 bus38 50 bus38 51 bus39 51 bus39 52 bus40 52 bus40 41 bus40 53 bus41 54 bus41 52 s_bahn41 87 s_bahn42 56 bus42 72 bus42 72 s_bahn43 57 bus44 58 bus45 58 bus45 60 bus45 59 bus45 46 bus46 47 bus46 61 bus46 58 s_bahn46 78 s_bahn46 74 ic46 79 ic47 62 bus48 62 bus48 63 bus49 50 bus49 66 bus51 67 bus51 52 bus51 68 bus52 69 bus52 67 s_bahn52 86 s_bahn53 54 bus53 69 bus54 55 bus54 70 bus55 71 bus55 89 s_bahn56 91 bus57 58 bus57 73 bus58 59 bus58 74 bus58 74 s_bahn58 75 bus58 77 s_bahn59 75 bus59 76 bus60 61 bus60 76 bus61 62 bus61 76 bus61 78 bus62 79 bus63 64 bus63 80 bus63 79 bus63 79 s_bahn63 65 s_bahn63 100 s_bahn64 65 bus64 81 bus65 66 bus65 82 bus65 67 s_bahn65 82 s_bahn66 67 bus66 82 bus67 68 bus67 84 bus67 82 s_bahn67 102 s_bahn67 79 ic67 111 ic67 89 ic68 69 bus68 85 bus69 86 bus70 71 bus70 87 bus71 72 bus71 89 bus72 91 bus72 90 bus72 105 s_bahn72 107 s_bahn73 74 bus73 92 bus74 92 bus74 75 bus74 94 s_bahn75 94 bus76 77 bus77 78 bus77 95 bus77 96 bus77 94 s_bahn77 78 s_bahn77 124 s_bahn78 79 bus78 97 bus78 79 s_bahn79 98 bus79 93 ic79 111 ic80 99 bus80 100 bus81 82 bus81 100 bus82 101 bus82 100 s_bahn82 140 s_bahn83 101 bus83 102 bus84 85 bus85 103 bus86 103 bus86 104 bus86 87 s_bahn86 102 s_bahn86 116 s_bahn87 88 bus87 105 s_bahn88 117 bus88 89 bus89 105 bus89 105 s_bahn89 140 ic89 128 ic90 105 bus90 91 bus91 105 bus91 107 bus92 93 bus93 94 bus93 94 s_bahn94 95 bus95 122 bus96 97 bus96 109 bus97 98 bus97 109 bus98 99 bus98 110 bus99 110 bus99 112 bus100 101 bus100 112 bus100 113 bus100 111 s_bahn101 114 bus102 103 bus102 115 bus102 127 s_bahn104 116 bus105 106 bus105 107 s_bahn105 108 bus105 108 s_bahn 106 107 bus
107 119 bus 107 161 s_bahn 108 117 bus 108 116 s_bahn 108 119 bus
108 135 s_bahn 109 110 bus 109 124 bus 110 111 bus 111 112 bus
111 124 bus 111 124 s_bahn 111 153 ic 111 163 ic 112 125 bus
113 114 bus 113 125 bus 114 115 bus 114 126 bus 114 131 bus
114 132 bus 115 127 bus 115 126 bus 116 117 bus 116 118 bus
116 127 bus 116 127 s_bahn 116 142 s_bahn 117 129 bus 118 129 bus
118 134 bus 118 142 bus 119 136 bus 120 121 bus 120 144 bus
121 122 bus 121 145 bus 122 123 bus 122 146 bus 122 144 s_bahn
122 123 s_bahn 123 124 bus 123 137 bus 123 148 bus 123 149 bus
123 144 s_bahn 123 165 s_bahn 123 124 s_bahn 124 138 bus 124 153 s_bahn
124 130 bus 125 131 bus 126 127 bus 126 140 bus 127 133 bus
127 134 bus 127 133 s_bahn 128 188 bus 128 185 ic 128 199 s_bahn
128 187 s_bahn 129 135 bus 129 142 bus 129 143 bus 130 131 bus
130 139 bus 132 140 bus 133 141 bus 133 140 bus 133 140 s_bahn
133 157 s_bahn 134 141 bus 134 142 bus 135 136 bus 135 143 bus
135 161 bus 135 128 s_bahn 135 161 s_bahn 136 162 bus 137 147 bus
138 150 bus 138 152 bus 139 140 bus 139 154 bus 139 153 bus
140 154 bus 140 156 bus 140 154 s_bahn 140 156 s_bahn 140 153 ic
140 128 ic 141 142 bus 141 158 bus 142 143 bus 142 128 bus
142 158 bus 142 157 s_bahn 142 128 s_bahn 143 128 bus 143 160 bus
144 145 bus 144 177 bus 144 163 s_bahn 145 146 bus 146 147 bus
146 163 bus 147 164 bus 148 149 bus 148 164 bus 149 150 bus
149 165 bus 150 151 bus 151 152 bus 151 165 bus 151 166 bus
152 153 bus 153 154 bus 153 166 bus 153 167 bus 153 154 s_bahn
153 180 s_bahn 153 184 s_bahn 153 163 ic 153 185 ic 154 155 bus
154 156 s_bahn 155 167 bus 155 168 bus 155 156 bus 156 157 bus
156 169 bus 156 157 s_bahn 156 184 s_bahn 157 158 bus 157 170 bus
157 185 s_bahn 158 159 bus 159 170 bus 159 172 bus 159 186 bus
159 198 bus 160 161 bus 160 173 bus 160 128 bus 161 174 bus
161 128 s_bahn 161 199 s_bahn 162 175 bus 163 177 bus 163 176 s_bahn
163 191 s_bahn 164 178 bus 164 179 bus 165 179 bus 165 180 bus
165 191 s_bahn 165 180 s_bahn 166 181 bus 166 183 bus 167 168 bus
167 183 bus 168 184 bus 169 184 bus 170 185 bus 171 173 bus
171 175 bus 171 199 bus 172 187 bus 173 174 bus 172 128 bus
173 188 bus 174 175 bus 176 177 bus 176 189 bus 176 190 s_bahn
178 189 bus 178 191 bus 179 191 bus 180 181 bus 180 184 s_bahn
180 193 bus 180 190 s_bahn 181 193 bus 181 182 bus 182 183 bus
182 195 bus 183 196 bus 184 196 bus 184 185 bus 184 185 s_bahn
184 197 bus 185 186 bus 185 187 s_bahn 185 199 s_bahn 186 198 bus
187 188 bus 187 198 bus 187 199 s_bahn 188 199 bus 189 190 bus
190 191 bus 190 192 bus 190 191 s_bahn 191 192 bus 192 194 bus
193 194 bus 194 195 bus 195 197 bus 196 197 bus 198 199 bus
108 115 ga 115 157 ga 157 194 ga
"""

def parse_graph(raw):
    # Fix stuck text: "bus1" -> "bus 1"
    normalized = re.sub(r'([a-zA-Z_]+)(\d+)', r'\1 \2', raw)
    tokens = normalized.split()

    try:
        start_index = 0
        if len(tokens) > 2 and tokens[0].isdigit() and tokens[1].isdigit():
             start_index = 2
    except:
        start_index = 0

    edges = []
    nodes = set()

    i = start_index
    while i < len(tokens):
        if i + 2 >= len(tokens): break
        try:
            u = int(tokens[i])
            v = int(tokens[i+1])
            t = tokens[i+2]

            edges.append((u, v, t))
            nodes.add(u)
            nodes.add(v)
            i += 3
        except ValueError:
            i += 1

    return sorted(list(nodes)), edges

nodes_list, edges_list = parse_graph(RAW_DATA)

# ================= GUI APP =================
class MapEditor:
    def __init__(self, root, img_path):
        self.root = root
        self.root.title("Scotland Yard Swiss - Map Node Editor")

        self.orig_img = None
        self.width = 1000
        self.height = 800

        # 1. SETUP VARIABLES
        self.physics_running = False
        self.velocities = {n: [0.0, 0.0] for n in nodes_list}
        self.node_pos = {}

        for node in nodes_list:
            if node in PREDEFINED_POSITIONS:
                self.node_pos[node] = PREDEFINED_POSITIONS[node][:]
            else:
                self.node_pos[node] = [100.0, 100.0]

        self.node_items = {}
        self.selected_node = None
        self.clicked_node_id = None

        # 2. LOAD IMAGE
        try:
            if os.path.exists(img_path):
                pil_image = Image.open(img_path)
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

        self.btn_physics = tk.Button(frame_btns, text="Start Physics (Bus Only)", command=self.toggle_physics)
        self.btn_physics.pack(side="left", padx=5, pady=5)

        lbl_info = tk.Label(frame_btns, text="Right-click (Empty) to Add Node | Right-click (Node) to Connect", bg="gray", fg="white")
        lbl_info.pack(side="right", padx=10)

        self.canvas = tk.Canvas(root, width=self.width, height=self.height, bg="grey")
        self.canvas.pack(side=tk.TOP, fill=tk.BOTH, expand=True)

        # 4. DRAW INITIAL
        if self.orig_img:
            self.canvas.create_image(0, 0, image=self.orig_img, anchor="nw", tags="bg")

        self.draw_edges()
        self.draw_nodes()

        # 5. MENUS
        self.node_menu = Menu(self.root, tearoff=0)
        self.node_menu.add_command(label="Delete Node", command=self.delete_selected_node_context)

        self.bg_menu = Menu(self.root, tearoff=0)
        self.bg_menu.add_command(label="Add Node Here", command=self.add_node_context)

        # 6. BINDINGS
        self.canvas.tag_bind("node", "<ButtonPress-1>", self.on_press)
        self.canvas.tag_bind("node", "<B1-Motion>", self.on_drag)
        self.canvas.tag_bind("node", "<ButtonRelease-1>", self.on_release)

        # UNIVERSAL RIGHT CLICK BINDING (ONE HANDLER TO RULE THEM ALL)
        self.canvas.bind("<Button-2>", self.on_right_click)
        self.canvas.bind("<Button-3>", self.on_right_click)

    # ================= CONTEXT MENUS =================

    def on_right_click(self, event):
        # 1. Determine where we clicked
        canvas_x = self.canvas.canvasx(event.x)
        canvas_y = self.canvas.canvasy(event.y)

        # 2. Check if we clicked ON TOP of a node
        # We search a small 10px box around the cursor for overlapping items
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

        # 3. Branch Logic
        if found_node_id is not None:
            # We clicked a node -> Trigger Node Menu
            self.show_node_menu(event, found_node_id)
        else:
            # We clicked empty space -> Trigger Background Menu
            self.click_x = canvas_x
            self.click_y = canvas_y
            self.bg_menu.post(event.x_root, event.y_root)

    def show_node_menu(self, event, node_id):
        self.clicked_node_id = node_id

        # Rebuild Menu
        self.node_menu.delete(0, "end")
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

        self.draw_single_node(new_id)
        self.canvas.tag_raise("node") # Ensure correct layer
        print(f"Added Node {new_id} at ({self.click_x}, {self.click_y})")

    def delete_selected_node_context(self):
        if self.clicked_node_id is None: return
        target = self.clicked_node_id

        if target in nodes_list: nodes_list.remove(target)
        if target in self.node_pos: del self.node_pos[target]
        if target in self.velocities: del self.velocities[target]

        # Remove edges
        global edges_list
        edges_list = [e for e in edges_list if e[0] != target and e[1] != target]

        # Remove Visuals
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

        # 1. Forces Init
        forces = {n: [0.0, 0.0] for n in nodes_list}

        # 2. Repulsion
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

        # 3. Attraction (Bus)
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

        # 4. Anchor
        for n in nodes_list:
            if n in PREDEFINED_POSITIONS:
                orig = PREDEFINED_POSITIONS[n]
                curr = self.node_pos[n]
                dx = orig[0] - curr[0]
                dy = orig[1] - curr[1]
                forces[n][0] += dx * PHYSICS_ANCHOR_K
                forces[n][1] += dy * PHYSICS_ANCHOR_K

        # 5. Integrate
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
            r = 10
            # Draw Oval
            item = self.canvas.create_oval(x-r, y-r, x+r, y+r, fill="white", outline="black", tags=("node", f"n{node}"))
            # Draw Text
            text = self.canvas.create_text(x, y, text=str(node), tags=("node", f"n{node}", "text"))
            self.node_items[node] = (item, text)

    def draw_nodes(self):
        for node in nodes_list:
            if node in self.node_items and node in self.node_pos:
                x, y = self.node_pos[node]
                r = 10
                item, text = self.node_items[node]
                self.canvas.coords(item, x-r, y-r, x+r, y+r)
                self.canvas.coords(text, x, y)

                if node == self.selected_node:
                    self.canvas.itemconfig(item, outline="red", width=3)
                else:
                    self.canvas.itemconfig(item, outline="black", width=1)
            elif node not in self.node_items:
                self.draw_single_node(node)

    def draw_edges(self):
        self.canvas.delete("edge")
        for u, v, t in edges_list:
            if u in self.node_pos and v in self.node_pos:
                x1, y1 = self.node_pos[u]
                x2, y2 = self.node_pos[v]
                color = COLORS.get(t, DEFAULT_COLOR)
                width = 3 if t in ['ic', 's_bahn'] else 2
                self.canvas.create_line(x1, y1, x2, y2, fill=color, width=width, tags="edge")

        # Explicit Z-Order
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
        print(f"Exporting to {OUTPUT_FILE}...")
        with open(OUTPUT_FILE, "w") as f:
            f.write("// AUTO-GENERATED MAP DATA\n")
            f.write("#include <map>\n#include <vector>\n#include <imgui.h>\n\n")
            f.write("enum class TransportType {\n    BUS,\n    S_BAHN,\n    IC,\n    GA,\n    HALBTAX,\n    TAXI,\n    UNDERGROUND\n};\n\n")
            f.write("std::map<int, ImVec2> nodePositions = {\n")
            for node in sorted(nodes_list):
                if node in self.node_pos:
                    x, y = self.node_pos[node]
                    f.write(f"    {{ {node}, ImVec2({int(x)}.0f, {int(y)}.0f) }},\n")
            f.write("};\n\n")
            f.write("struct Connection {\n    int from;\n    int to;\n    TransportType type;\n};\n\n")
            f.write("std::vector<Connection> mapConnections = {\n")
            for u, v, t in edges_list:
                cpp_type = CPP_ENUM_MAP.get(t, "TransportType::BUS")
                f.write(f"    {{ {u}, {v}, {cpp_type} }},\n")
            f.write("};\n")
        print("Done! Check 'game_board_data.cpp'.")

if __name__ == "__main__":
    root = tk.Tk()
    app = MapEditor(root, IMAGE_FILE)
    root.mainloop()
