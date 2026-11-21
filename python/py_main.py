from tkinter import *
from tkinter import ttk
from pathlib import Path
import csv

CARD_WIDTH = 160
CARD_HEIGHT = 200
COLUMNS = 4
MAX_CARDS = 100   # widgets are slow to create, so cap how many are drawn


class MovieCard(Frame):
    """A white card with a small ID, a big title and a grey 'shadow' strip."""

    def __init__(self, parent, movie_id, title):
        super().__init__(parent, bg="#999999")

        card = Frame(self, bg="white", width=CARD_WIDTH, height=CARD_HEIGHT)
        card.pack(pady=(0, 4))
        card.pack_propagate(False)

        Label(card, text=movie_id, bg="white", font=("Segoe UI", 9)).pack(pady=(10, 0))
        Label(
            card,
            text=title,
            bg="white",
            font=("Segoe UI", 14, "bold"),
            wraplength=CARD_WIDTH - 20,
            justify="center",
        ).pack(expand=True)


class App:

    def __init__(self):
        self.root = Tk()
        self.root.title("BlockFlix")
        self.root.geometry("800x600")
        self.root.minsize(400, 300)

        self.root.columnconfigure(0, weight=1)
        self.root.rowconfigure(0, weight=1)

        self.frm = ttk.Frame(self.root, padding=10)
        self.frm.grid(row=0, column=0, sticky="nsew")
        self.frm.columnconfigure(0, weight=1)
        self.frm.rowconfigure(1, weight=1)

        # Top bar = search box + button
        self.topbar = ttk.Frame(self.frm)
        self.topbar.grid(row=0, column=0, sticky="ew", pady=(0, 10))
        self.topbar.columnconfigure(0, weight=1)

        self.search_text = StringVar()
        self.inputbox = ttk.Entry(self.topbar, textvariable=self.search_text)
        self.inputbox.grid(row=0, column=0, sticky="ew", padx=(0, 5))
        self.search_text.trace_add("write", self.inputbox_changed)

        self.button = ttk.Button(self.topbar, text="Load movies", command=self.load_csv)
        self.button.grid(row=0, column=1)

        # Scrollable results area: canvas + scrollbar side by side
        self.container = ttk.Frame(self.frm)
        self.container.grid(row=1, column=0, sticky="nsew")
        self.container.columnconfigure(0, weight=1)
        self.container.rowconfigure(0, weight=1)

        self.canvas = Canvas(self.container, highlightthickness=0, bg="#f0f0f0")
        self.canvas.grid(row=0, column=0, sticky="nsew")

        self.scrollbar = ttk.Scrollbar(self.container, orient="vertical", command=self.canvas.yview)
        self.scrollbar.grid(row=0, column=1, sticky="ns")
        self.canvas.configure(yscrollcommand=self.scrollbar.set)

        # The frame that actually holds the cards lives inside the canvas
        self.results = ttk.Frame(self.canvas)
        self.results_window = self.canvas.create_window((0, 0), window=self.results, anchor="nw")

        # Equal-width columns so the cards spread evenly across the window
        for col in range(COLUMNS):
            self.results.columnconfigure(col, weight=1, uniform="cards")

        self.results.bind("<Configure>", self.update_scroll_region)
        self.canvas.bind("<Configure>", self.resize_results)
        self.root.bind_all("<MouseWheel>", self.on_mousewheel)

        self.root.mainloop()

    def update_scroll_region(self, event=None):
        self.canvas.configure(scrollregion=self.canvas.bbox("all"))

    def resize_results(self, event):
        # Keep the card frame as wide as the visible canvas
        self.canvas.itemconfigure(self.results_window, width=event.width)

    def on_mousewheel(self, event):
        self.canvas.yview_scroll(int(-event.delta / 120), "units")

    def spawn_card(self, index, movie):
        row, col = divmod(index, COLUMNS)
        MovieCard(self.results, movie["id"], movie["title"]).grid(
            row=row, column=col, padx=5, pady=5
        )

    def clear_results(self):
        for child in self.results.winfo_children():
            child.destroy()
        self.canvas.yview_moveto(0)

    def inputbox_changed(self, *args):
        print(self.search_text.get())

    def load_csv(self):
        self.clear_results()


        # with open(Path("tmdb_dataset") / "movies.csv", encoding="utf-8", newline="") as file:
        #     reader = csv.DictReader(file)

        #     for i, movie in enumerate(reader):
        #         if i >= MAX_CARDS:
        #             break
        #         self.spawn_card(i, movie)


app = App()