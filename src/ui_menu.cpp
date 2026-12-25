// Console UI's main menu (ui_menu.h): the top row, the eight tiles, their keys and touches, the top panel's pane.
#include "ui_menu.h"
#include "ui_internal.h"
#include "ui_kit.h"
#include "ui_browse.h"
#include "ui_home.h"
#include "ui_playlists.h"
#include "ui_music.h"
#include "ui_videos.h"
#include "ui_books.h"
#include "ui_search.h"
#include "ui_kit.h"
#include "previewpane.h"
#include "playlists.h"
#include "mediaindex.h"
#include <algorithm>

namespace bp
{
	namespace
	{
		const char* const NAMES[lay::MENU_TILES] = {"최근", "파일", "음악", "동영상", "책", "확장 기능", "설정", "검색"};
		const Ui::Glyph* const GLYPHS[lay::MENU_TILES] = {&G_CLOCK, &G_FOLDER, &G_NOTE, &G_FILM, &G_BOOK, &G_BLOCKS, &G_GEAR, &G_SEARCH};
		// what the top panel says of each place while its tile has the cursor
		const char* const SENTENCES[lay::MENU_TILES] = {
			"최근 재생한 영상, 음악, 책을 확인하세요.",
			"SD 카드와 네트워크 공유 폴더를 탐색하세요.",
			"앨범과 아티스트별 음악 및 재생 목록입니다.",
			"SD 카드의 동영상과 이어보기 목록입니다.",
			"SD 카드의 책, 만화, 문서입니다.",
			"바나나플레이어의 확장 기능을 관리합니다.",
			"재생, 자막, 화면, 테마 등의 설정입니다.",
			"음악, 앨범, 아티스트, 영상, 책의 이름으로 검색합니다.",
		};

		std::string count(size_t n, const char* one, const char* many)
		{
			return std::to_string(n) + " " + (n == 1 ? one : many);
		}
	}

	const std::vector<Ui::Shell::Section>& Ui::MainMenu::order()
	{
		using Section = Shell::Section;
		static const std::vector<Section> o = {Section::Home, Section::Files, Section::Music, Section::Videos, Section::Books,
			Section::Extensions, Section::Settings, Section::Search};
		return o;
	}

	int Ui::MainMenu::tileOf(Shell::Section s)
	{
		const auto& o = order();
		auto it = std::find(o.begin(), o.end(), s);
		return it == o.end() ? -1 : (int)(it - o.begin());
	}

	// ---- opening and leaving ----

	void Ui::MainMenu::open(Player& p, int tile, bool fromStart)
	{
		if (ui.page == Page::Menu) fromStart = fromStart && back.set;	// (already here: keep the way back as it is)
		else if (fromStart) back = Back{true, ui.page, ui.cursor, ui.scroll};
		else back = Back{};
		ui.page = Page::Menu;
		focus = tile >= 0 && tile < lay::MENU_TILES ? tile : lay::MENU_AT_TOP;
		if (focus >= 0) col = focus % lay::MENU_COLS;
		pressed = -1;
		pressedMark = false;
		ui.ctxOpen = false;
		// the top row's Continue reads Recent as Home lists it
		ui.browse->homeView->listRecent(p);
		notesAt = 0;
		readNotes(p);
		fprintf(stderr, "ui: main menu (%s), focus %d\n", fromStart ? "START: back to where it was pressed" : "the root", focus);
	}

	void Ui::MainMenu::goBack(Player& p)
	{
		if (!back.set) return;
		Back b = back;
		back = Back{};
		// the player, only while something still plays (else the menu stays: there is nothing to go back to)
		if (b.page == Page::Main && !ui.nowPlayable(p)) return;
		ui.page = b.page;
		ui.cursor = b.cursor;
		ui.scroll = b.scroll;
		fprintf(stderr, "ui: main menu, back to page %d\n", (int)b.page);
	}

	void Ui::MainMenu::openTile(int tile, Player& p)
	{
		if (tile < 0 || tile >= lay::MENU_TILES) return;
		fprintf(stderr, "ui: main menu, %s\n", NAMES[tile]);
		back = Back{};
		ui.shell->openSection(order()[tile], p);
	}

	void Ui::MainMenu::activateTop(Player& p)
	{
		Home::Continue c = ui.browse->homeView->continueOf(p);
		if (c.live) ui.goNowPlaying(p);
		else if (c.shown) ui.browse->homeView->openContinue(c, p);
		else openTile(tileOf(Shell::Section::Files), p);	// nothing played yet: Files
	}

	// ---- the tiles' summaries ----

	void Ui::MainMenu::readNotes(const Player& p)
	{
		Uint32 now = SDL_GetTicks();
		if (notesAt && now - notesAt < 1000) return;
		notesAt = now;
		std::vector<std::string> n(lay::MENU_TILES);
		const Home& home = *ui.browse->homeView;
		n[0] = !p.settings.keepHistory ? "History is off" : home.recent.empty() ? "Nothing yet" : count(home.recent.size(), "item", "items");
		size_t cards = 0;
		for (auto& r : ui.places()) cards += r.card;
		n[1] = cards ? count(cards, "card", "cards") : count(ui.places().size(), "place", "places");
		auto snap = ui.mediaIndex ? ui.mediaIndex->snapshot() : nullptr;
		size_t lists = ui.browse->playlists->plStore ? ui.browse->playlists->plStore->list().size() : 0;
		n[2] = snap && !snap->songs.empty() ? count(snap->songs.size(), "song", "songs") + " \xC2\xB7 " + count(lists, "list", "lists")
			: "No songs yet";
		n[3] = snap && !snap->videos.empty() ? count(snap->videos.size(), "video", "videos") : "No videos yet";
		ui.books->build();
		n[4] = !ui.books->shelf.empty() ? count(ui.books->shelf.size(), "book", "books") : "책이 없습니다";
		n[5] = p.settings.mangaOn ? "만화 뷰어" : "None on";
		n[6] = std::string("Theme: ") + theme::themeNames()[std::clamp(p.settings.theme, 0, theme::themeCount() - 1)];
		n[7] = "Songs, videos and books";
		notes = std::move(n);
	}

	void Ui::MainMenu::tick(Player& p) { readNotes(p); }

	// ---- keys and touches ----

	bool Ui::MainMenu::key(Button b, Player& p)
	{
		switch (b)
		{
		case Button::Up: focus = lay::mainMenuStep(focus, 0, -1, col); break;
		case Button::Down: focus = lay::mainMenuStep(focus, 0, 1, col); break;
		case Button::Left: focus = lay::mainMenuStep(focus, -1, 0, col); break;
		case Button::Right: focus = lay::mainMenuStep(focus, 1, 0, col); break;
		case Button::A:
			if (focus == lay::MENU_AT_TOP) activateTop(p);
			else openTile(focus, p);
			break;
		// B goes back to where START was pressed; with nowhere to go back to, it asks to quit (Cancel first)
		case Button::B:
			if (back.set) goBack(p);
			else ui.askQuit();
			break;
		case Button::Start: goBack(p); break;
		case Button::Select: ui.goNowPlaying(p); break;
		case Button::X: openMoreSheet(p); break;
		case Button::L3: ui.search->open(p); break;
		default: break;
		}
		return false;
	}

	bool Ui::MainMenu::pointer(const Pointer& pt, int x, int y, Player& p)
	{
		lay::MainMenu m = lay::mainMenu();
		constexpr int STATUS = -10;
		if (pt.kind == Pointer::Down)
		{
			pressed = lay::mainMenuAt(m, x, y);
			if (pressed < 0 && pressed != lay::MENU_AT_TOP && pressed != lay::MENU_AT_MORE && ui.shell->statusHit().hit(x, y))
				pressed = STATUS;
			pressedMark = pressed == lay::MENU_AT_TOP && ui.nowPlayable(p) && lay::continueCard(m.top).pic.hit(x, y);
			if (pressed >= 0 || pressed == lay::MENU_AT_TOP) focus = pressed;
			return false;
		}
		if (pt.kind != Pointer::Up) return false;
		int was = pressed;
		bool mark = pressedMark;
		pressed = -1;
		pressedMark = false;
		if (was == STATUS)
		{
			if (ui.shell->statusHit().hit(x, y)) ui.toggleQuick(p);
			return false;
		}
		if (was == -1 || lay::mainMenuAt(m, x, y) != was) return false;
		if (was == lay::MENU_AT_MORE) openMoreSheet(p);
		else if (was == lay::MENU_AT_TOP && mark) ui.miniToggle(p);	// the play mark pauses
		else if (was == lay::MENU_AT_TOP) activateTop(p);
		else openTile(was, p);
		return false;
	}

	void Ui::MainMenu::openMoreSheet(Player& p)
	{
		(void)p;
		ui.openMore([this](const Player&) {
			MoreSpec m;
			m.glyph = &G_GRID;
			m.title = "메인 메뉴";
			m.note = "콘솔 UI";
			auto row = [](const Glyph* g, const std::string& label, const std::string& note, std::function<bool(Player&)> act) {
				MoreItem i;
				i.glyph = g;
				i.label = label;
				i.note = note;
				i.act = std::move(act);
				return i;
			};
			m.rows.push_back(row(&G_SUN, "빠른 설정", "", [this](Player& pl) { ui.toggleQuick(pl); return false; }));
			// (the dashboard has no tile: its page is here, in Quick settings and in About)
			m.rows.push_back(row(&G_QR, "웹 대시보드", "", [this](Player&) { ui.openWeb(); return false; }));
			m.rows.push_back(row(&G_HOME, "Back to Normal", "The rail at the left; START opens Settings", [](Player& pl) {
				Settings st = pl.settings;
				st.consoleUi = false;
				pl.setSettings(st);
				fprintf(stderr, "layout: Normal chosen (the main menu's More)\n");
				return false;
			}));
			m.rows.push_back(row(&G_POWER, "종료", "", [this](Player&) { ui.askQuit(); return false; }));
			return m;
		}, "menumore");
	}

	// ---- drawing ----

	std::vector<Ui::Hint> Ui::MainMenu::hints(const Player& p) const
	{
		std::vector<Hint> h;
		if (focus == lay::MENU_AT_TOP)
		{
			Home::Continue c = ui.browse->homeView->continueOf(p);
			h.push_back({"A", c.live ? "플레이어" : c.shown ? (c.key.empty() ? "열기" : c.key) : "파일 열기"});
		}
		else h.push_back({"A", "열기"});
		h.push_back({"B", back.set ? "뒤로" : "종료"});
		h.push_back({"X", "더 보기"});
		if (ui.nowPlayable(p) && focus != lay::MENU_AT_TOP) h.push_back({"SELECT", "플레이어"});
		if (back.set) h.push_back({"START", "뒤로"});
		h.push_back({"F", "Quick"});
		return h;
	}

	void Ui::MainMenu::drawTop(const lay::Box& box, const Player& p)
	{
		Kit& k = *ui.kit;
		Home& home = *ui.browse->homeView;
		Home::Continue c = home.continueOf(p);
		Kit::Card card;
		card.focused = focus == lay::MENU_AT_TOP;
		card.pressed = pressed == lay::MENU_AT_TOP && !pressedMark;
		if (c.shown)
		{
			card.kind = c.kind;
			card.label = c.label;
			card.title = c.title;
			card.note = c.note;
			card.progress = c.frac;
			card.off = !c.missing.empty();
			// Now playing: the key is the player (SELECT does the same), the picture's mark pauses; else the card's key
			card.key = c.live ? "플레이어" : c.key;
			card.keyGlyph = c.live ? nullptr : card.off ? nullptr : &G_PLAY;
			auto art = home.pictureFor(c.path, c.kind, c.artKey.empty() ? c.title : c.artKey, 10);
			bool live = c.live, paused = c.paused;
			card.picture = [this, &k, art, live, paused, kind = c.kind](Rect r) {
				if (art) art(r);
				else
				{
					Kit::Card plain;
					plain.kind = kind;
					k.pictureOf(r, plain, 10);
				}
				if (!live) return;
				// the play mark: a round key over the picture's middle (a tap pauses or plays)
				Rect mk{r.x + r.w / 2 - 17, r.y + r.h / 2 - 17, 34, 34};
				ui.fillRound(mk, pressedMark ? PRESSED : BG, 17);
				ui.drawGlyphMid(paused ? G_PLAY : G_PAUSE, mk.x + mk.w / 2 + (paused ? 1 : 0), mk.y + mk.h / 2, ACCENT, 2);
			};
			if (card.off) card.picture = nullptr;
		}
		else
		{
			// an empty library (or the history off): one key to Files
			card.kind = &G_FOLDER;
			card.label = "Start here";
			card.title = "재생 기록이 없습니다";
			card.note = "Your videos, songs and books are in Files.";
			card.key = "파일 열기";
		}
		k.continueCard(lay::continueCard(box), card);
	}

	void Ui::MainMenu::draw(const Player& p)
	{
		Kit& k = *ui.kit;
		lay::MainMenu m = lay::mainMenu();
		ShellHead h;
		h.title = "바나나플레이어";
		h.back = false;
		h.brand = true;
		h.more = true;
		ui.shell->drawHead(h, p);
		drawTop(m.top, p);
		for (int i = 0; i < lay::MENU_TILES; i++)
		{
			Kit::Tile t;
			t.glyph = GLYPHS[i];
			t.name = NAMES[i];
			t.note = i < (int)notes.size() ? notes[i] : "";
			t.focused = focus == i;
			t.pressed = pressed == i;
			k.menuTile(m.tile[i], t);
		}
		k.hints(m.hints, hints(p));
	}

	std::string Ui::MainMenu::signature(const Player& p) const
	{
		Home::Continue c = ui.browse->homeView->continueOf(p);
		std::string s = "|menu" + std::to_string(focus) + "." + std::to_string(pressed) + (pressedMark ? "m" : "") +
			(back.set ? "b" : "") + "|" + c.label + "|" + c.title + "|" + c.note + "|" + c.key + (c.paused ? "p" : "") +
			std::to_string((int)(c.frac * 200)) + "|a" + std::to_string(ui.artSerial);
		for (auto& n : notes) s += "|" + n;
		return s;
	}

	void Ui::MainMenu::topPane(PaneSpec& out, const Player& p) const
	{
		out = PaneSpec{};
		out.label = "메인 메뉴";
		if (focus == lay::MENU_AT_TOP)
		{
			Home::Continue c = ui.browse->homeView->continueOf(p);
			out.title = c.shown ? c.title : "재생 기록이 없습니다";
			out.text = c.shown ? c.note : "Copy videos, songs and books onto a card, or open the Web dashboard to send them from a computer.";
			out.keys = {{"A", c.shown ? (c.key.empty() ? "열기" : c.key) : "파일 열기"}, {"START", "메인 메뉴"}};
		}
		else
		{
			out.title = NAMES[focus];
			out.text = SENTENCES[focus];
			if (focus < (int)notes.size()) out.rows = {{"지금", notes[focus]}};
			out.keys = {{"A", "열기"}, {"L2/R2", "메뉴"}, {"F", "빠른 설정"}};
		}
		out.key = "menu|" + std::to_string(focus) + "|" + out.title + "|" + out.text;
		for (auto& r : out.rows) out.key += "|" + r.second;
	}

	// ---- the layout (Ui's: main calls these) ----

	void Ui::startMenu(Player& p)
	{
		if (consoleUi()) mainMenu->open(p, lay::MENU_AT_TOP, false);
	}

	void Ui::layoutChanged(Player& p)
	{
		// the main menu is Console UI's alone: in Normal its place is Home. Every other page is in both (Settings,
		// where the switch is, stays)
		if (!consoleUi() && page == Page::Menu)
		{
			page = Page::Browse;
			browse->homeView->goHome(Home::HOME_CARDS, 0, p);
		}
		// and Home is Console UI's Recent: switched there from Home (its More), the main menu is where to land
		else if (consoleUi() && page == Page::Browse && browse->atHome()) mainMenu->open(p, lay::MENU_AT_TOP, false);
	}
}
