// Which Preview pane the top panel shows while nothing plays (previewpane.h; docs/redesign/components.md, Preview
// pane): it follows the bottom panel's cursor, so every shell section tells what is under the cursor on the top screen.
// Read from state the pages already hold: nothing is read from the disk but a file's size; pictures and a video's facts
// come from caches filled off the main thread (ui_mediaart.h), asked here. The pane is composed again only when its key
// changes (topscreen.cpp): a picture landing is in it.
#include "ui.h"
#include "format.h"
#include "previewpane.h"
#include "ui_books.h"
#include "ui_catalogs.h"
#include "ui_browse.h"
#include "ui_home.h"
#include "ui_internal.h"
#include "ui_music.h"
#include "ui_search.h"
#include "ui_settings.h"
#include "ui_videos.h"
#include "ui_mediaart.h"
#include "ui_manga.h"
#include "ui_menu.h"
#include "ui_glyphs.h"
#include "durations.h"
#include "resume.h"
#include "videocache.h"
#include <sys/stat.h>
#include <ctime>

namespace bp
{
	namespace
	{
		const char* const MID = " \xC2\xB7 ";
		const char* const CRUMB = " \xE2\x80\xBA ";

		std::string noExt(const std::string& name)
		{
			size_t dot = name.rfind('.');
			return dot == std::string::npos || dot == 0 ? name : name.substr(0, dot);
		}

		// "12 Nov 2026": when the file last changed
		std::string rowDay(int64_t mtime)
		{
			time_t t = (time_t)mtime;
			struct tm tmv;
			if (!mtime || !localtime_r(&t, &tmv)) return "";
			char out[32];
			if (strftime(out, sizeof out, "%d %b %Y", &tmv) == 0) return "";
			return out;
		}

		std::string upper(std::string s)
		{
			std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return (char)std::toupper(c); });
			return s;
		}
	}

	bool Ui::topPane(PaneSpec& out, const Player& p, bool idle) const
	{
		if (topPaneGallery(out)) return true;
		if (page == Page::Settings && settingsPage && settingsPage->topPane(out)) return true;
		if ((page == Page::MangaRead || page == Page::MangaSeries) && manga && manga->waitingPane(out)) return true;
		if ((page == Page::Manga || page == Page::MangaSources) && manga && manga->obsoletePane(out, p)) return true;
		return idle && idlePane(out, p);
	}

	void Ui::videoPane(PaneSpec& out, const std::string& path, const std::string& name, long long size, int64_t mtime,
		const Player& p) const
	{
		// the spec's Files › a video: its frame across the top, what it is and where it was left, its facts two to a
		// line. The frame and the facts come from the videos' cache (ui_mediaart.h): asked here, shown when they land
		out.hero = true;
		out.heroArt = mediaArt->frame(path);
		const VideoMeta* m = mediaArt->meta(path);
		const ResumeEntry* e = p.resumeStore().find(path);
		double secs = m && m->duration > 0 ? m->duration : -1;
		if (secs <= 0) cachedDuration(path, secs);
		if (e && e->position >= 0)
			out.label = "영상" + std::string(MID) + "left at " + formatTime(e->position) +
				(secs > 0 ? " of " + formatTime(secs) : "");
		else if (e && e->duration > 0) out.label = "영상" + std::string(MID) + "watched";
		else out.label = "영상" + std::string(MID) + "not played yet";
		out.title = name;
		std::string length = m ? videoLengthLabel(*m) : "";
		if (length.empty() && secs > 0) length = formatTime(secs);
		auto row = [&](const char* k, const std::string& v) { if (!v.empty()) out.rows.push_back({k, v}); };
		row("길이", length);
		row("크기", size > 0 ? formatBytes(size) : "");
		if (m)
		{
			row("화면", videoPictureLabel(*m));
			row("변경됨", rowDay(mtime));
			row("오디오", videoAudioLabel(*m));
			row("자막", videoSubsLabel(*m));
		}
		else row("변경됨", rowDay(mtime));
		row("포함", baseName(parentFolder(path)));
		out.keys = {{"A", e && e->position >= 0 ? "이어보기" : "재생"}, {"X", "더 보기"}};
		// composed again when what it shows changes: the frame landing, the facts, the place
		out.key = "vid|" + path + "|" + out.label + (out.heroArt ? "|f" : "");
		for (auto& r : out.rows) out.key += "|" + r.second;
	}

	bool Ui::idlePane(PaneSpec& out, const Player& p) const
	{
		out = PaneSpec{};
		auto keys = [&](std::vector<std::pair<std::string, std::string>> k) { out.keys = std::move(k); };
		auto plural = [](size_t n, const char* one, const char* many) { return std::to_string(n) + " " + (n == 1 ? one : many); };

		if (page == Page::Menu && mainMenu)
		{
			mainMenu->topPane(out, p);
			return true;
		}
		if (page == Page::Settings && settingsPage)
		{
			std::vector<int> rows = settingsPage->settingRows();
			out.key = "set|" + std::to_string(setGroup) + "|" + std::to_string(cursor);
			out.label = std::string("설정") + (setGroup >= 0 ? CRUMB + std::string(GROUP_NAMES[setGroup]) : "");
			if (setGroup >= 0 && cursor >= 0 && cursor < (int)rows.size())
			{
				const SettingDef* d = rowDef(rows[cursor]);
				out.title = d ? d->label : GROUP_NAMES[setGroup];
				out.text = settingsPage->settingHelp(rows[cursor]);
			}
			else
			{
				out.title = setGroup >= 0 ? GROUP_NAMES[setGroup] : "설정";
				out.text = "Open a group to see what each setting does here.";
			}
			keys({{"Left/Right", "변경"}, {"B", "뒤로"}});
			return true;
		}
		if (page == Page::Search && search)
		{
			out.key = "search|" + search->query;
			out.label = "라이브러리 검색";
			out.title = search->query.empty() ? "검색" : "\xE2\x80\x9C" + search->query + "\xE2\x80\x9D";
			out.text = search->query.empty() ? "Find a song, a video or a book in your library by its name." : "Music, Videos and Books: L / R choose a kind.";
			keys({{"B", "닫기"}});
			return true;
		}
		if (page == Page::ExtSection || page == Page::Extensions)
		{
			out.key = std::string("ext|") + (page == Page::Extensions ? "m" : "s");
			out.label = "확장 기능";
			out.title = page == Page::Extensions ? "확장 기능 관리" : "확장 기능";
			out.text = "An extension adds to Banana Player. Nothing of one shows or runs until you turn it on.";
			keys({{"A", "열기"}, {"B", "뒤로"}});
			return true;
		}
		if (page == Page::Videos && videos)
		{
			auto snap = videos->snapshot();
			const auto& rows = videos->rowsFor(p);
			out.label = "동영상";
			std::string from = snap ? videos->fromLine(*snap) : "";
			if (videos->cursor >= 0 && videos->cursor < (int)rows.size())
			{
				const auto& r = rows[videos->cursor];
				if (!r.folder)
				{
					videoPane(out, r.path, r.name, r.size, r.mtime, p);
					return true;
				}
				out.key = "vid|" + r.path;
				out.label = "폴더";
				out.title = r.name;
				out.rows = {{"Holds", plural(r.videos, "video", "videos")}};
				out.rows.push_back({"포함", baseName(r.path.substr(0, r.path.rfind('/')))});
				out.text = from;
				keys({{"A", "열기"}, {"X", "더 보기"}});
				return true;
			}
			out.key = "vid|" + from;
			out.title = "동영상";
			out.text = from.empty() ? "Put videos in a folder named Videos or Movies on a card." : from;
			return true;
		}
		if (page == Page::Music && music)
		{
			auto snap = music->snapshot();
			out.label = "음악";
			out.title = "음악";
			if (snap)
			{
				std::string from = mediaFromWords(snap->musicFolders);
				out.text = from.empty() ? "Put music in a folder named Music on a card." : "From " + from + MID + plural(snap->albums.size(), "album", "albums");
				int ai = music->albumAt;
				if (ai < 0 && music->view == 0) ai = music->cursor;
				if (ai >= 0 && ai < (int)snap->albums.size())
				{
					const MediaAlbum& a = snap->albums[ai];
					out.cover = true;
					out.coverSquare = true;
					// the album's art: its first song's (the picture in the file, else the cover beside it)
					std::string song = a.songs.empty() ? "" : snap->songs[a.songs.front()].path;
					out.coverArt = mediaArt->paneCover(song, false);
					out.label = "앨범";
					out.title = snap->at(a.name);
					out.text = a.albumArtist ? snap->at(a.albumArtist) : "";
					out.rows = {{"곡", std::to_string(a.songs.size())}};
					out.key = "alb|" + std::to_string(ai) + "|" + out.title + (out.coverArt ? "|art" : "");
					keys({{"A", "열기"}, {"X", "더 보기"}});
					return true;
				}
				int ri = music->artistAt >= 0 ? music->artistAt : music->view == 1 ? music->cursor : -1;
				if (ri >= 0 && ri < (int)snap->artists.size())
				{
					const MediaArtist& ar = snap->artists[ri];
					out.label = "아티스트";
					out.title = snap->at(ar.name);
					out.rows = {{"앨범", std::to_string(ar.albums.size())}, {"곡", std::to_string(ar.songs)}};
					out.key = "art|" + std::to_string(ri) + "|" + out.title;
					keys({{"A", "열기"}, {"X", "더 보기"}});
					return true;
				}
			}
			out.key = "music|" + out.text;
			return true;
		}
		if (page == Page::Books && books)
		{
			if (books->onCatalogs() && books->catalogs->topPane(out)) return true;
			books->build();
			const Ui::Books::Shelf* b = books->focused();
			if (b)
			{
				out.cover = true;
				out.coverArt = mediaArt->paneCover(b->path, true);
				out.label = "책";
				if (!out.coverArt) { out.genTitle = b->name; out.genFmt = b->path; }
				out.title = b->name;
				if (b->progress >= 0) out.rows = {{"진행률", std::to_string((int)(b->progress * 100 + 0.5)) + "%"}};
				out.text = upper(baseName(b->path).substr(baseName(b->path).rfind('.') == std::string::npos ? 0 : baseName(b->path).rfind('.') + 1));
				out.key = "book|" + b->path + (out.coverArt ? "|art" : "");
				keys({{"A", "읽기"}, {"X", "더 보기"}});
				return true;
			}
			out.key = "books|" + books->fromWords;
			out.label = "책";
			out.title = "책";
			out.text = books->fromWords.empty() ? "Put books in a folder named Books on a card." : "From " + books->fromWords + MID + plural(books->shelf.size(), "book", "books");
			return true;
		}
		if (page == Page::Browse && browse)
		{
			if (browse->atHome())
			{
				Home& h = *browse->homeView;
				if (h.recent.empty())
				{
					out.key = "welcome";
					out.welcome = true;
					out.label = "환영합니다";
					out.title = "바나나플레이어";
					out.text = "Videos, music, photos and books from your cards, on two screens.";
					out.rows = {{"1. Play what is on the card", "Files lists every folder."},
						{"2. Send files from your phone", "Web dashboard: scan the code, then upload."},
						{"3. Play from a computer", "Network finds shared folders on your Wi-Fi."}};
					keys({{"L2/R2", "메뉴"}, {"START", "설정"}, {"F", "빠른 설정"}});
					return true;
				}
				out.label = "홈";
				if (h.homeZone == Home::HOME_CARDS && h.homeStrip >= 0 && h.homeStrip < h.stripCards())
				{
					const auto& r = h.recent[h.homeStrip];
					out.key = "home|" + r.path + "|" + r.at;
					out.label = "최근";
					out.title = r.name;
					out.text = r.sub;
					out.rows = {{"위치", r.where}};
					if (!r.at.empty()) out.rows.push_back({"Left at", r.at});
					keys({{"A", "재생"}, {"X", "더 보기"}, {"L3", "검색"}});
					return true;
				}
				out.key = "home|" + std::to_string(h.stripCards());
				out.title = "바나나플레이어";
				out.text = "What you played is under Recent. The sections are in the rail, one L or R away.";
				out.rows = {{"최근", std::to_string(h.stripCards())}};
				keys({{"L2/R2", "메뉴"}, {"L3", "검색"}});
				return true;
			}
			// Files' first page: the storage under the cursor (its room, what fills it)
			if (browse->placePane(out, cursor)) return true;
			std::string sel = browseSelection();
			out.label = browse->filesTitle();
			if (browse->filesPage() && !sel.empty() && sel != "..")
			{
				out.key = "file|" + sel;
				bool folder = browse->folderRow(cursor);
				std::string name = baseName(sel);
				out.title = name;
				struct stat st;
				if (!folder && !pseudoDir(sel) && !isNetPath(sel) && stat(sel.c_str(), &st) == 0) out.rows.push_back({"크기", formatBytes(st.st_size)});
				out.rows.insert(out.rows.begin(), {"종류", folder ? "폴더" : upper(name.rfind('.') == std::string::npos ? "파일" : name.substr(name.rfind('.') + 1))});
				out.rows.push_back({"포함", browse->filesCrumb()});
				keys({{"A", folder ? "열기" : "재생"}, {"X", "더 보기"}, {"Y", "선택"}});
				return true;
			}
			out.key = "browse|" + browse->browseDir + "|" + sel;
			out.title = sel.empty() || sel == ".." ? browse->filesTitle() : baseName(sel);
			out.text = browse->filesCrumb();
			keys({{"A", "열기"}, {"B", "뒤로"}});
			return true;
		}
		// every other page (Info, About, the Web page, Manga's): the plain pane
		out.key = "idle";
		out.label = "바나나플레이어";
		out.title = "재생 중인 항목 없음";
		out.text = "Pick a video or a song on the bottom screen.";
		return true;
	}
}
