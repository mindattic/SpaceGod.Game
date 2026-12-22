// US-T1248: the interface in another language (LanguageTable.h).

#include "Localisation/LanguageTable.h"

#include <algorithm>
#include <cctype>

namespace SpaceGod::Core
{
	namespace
	{
		constexpr size_t MostAnswers = 8192;
		constexpr int Deepest = 4;

		bool HasLetters(const std::string& s)
		{
			int run = 0;
			for (char c : s)
			{
				run = std::isalpha(static_cast<unsigned char>(c)) ? run + 1 : 0;
				if (run >= 2) return true;
			}
			return false;
		}

		std::string Lower(std::string s)
		{
			for (char& c : s)
				if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
			return s;
		}

		bool Shouted(const std::string& s)
		{
			bool any = false;
			for (char c : s)
			{
				if (c >= 'a' && c <= 'z') return false;
				any = any || (c >= 'A' && c <= 'Z');
			}
			return any;
		}

		/// Capitals, with the accented letters of Latin-1 (UTF-8 C3 A0 to C3 BE, less the division sign). The sharp s stays.
		std::string Upper(std::string s)
		{
			for (size_t i = 0; i < s.size(); i++)
			{
				unsigned char c = static_cast<unsigned char>(s[i]);
				if (c >= 'a' && c <= 'z') s[i] = static_cast<char>(c - 32);
				else if (c == 0xC3 && i + 1 < s.size())
				{
					unsigned char d = static_cast<unsigned char>(s[++i]);
					if (d >= 0xA0 && d <= 0xBE && d != 0xB7) s[i] = static_cast<char>(d - 0x20);
				}
			}
			return s;
		}
	}

	void LanguageTable::Clear()
	{
		exact.clear();
		folded.clear();
		patterns.clear();
		answers.clear();
	}

	void LanguageTable::Add(const std::string& english, const std::string& translated)
	{
		if (english.empty() || translated.empty()) return;
		answers.clear();
		Pattern p;
		std::string piece;
		for (size_t i = 0; i < english.size(); i++)
		{
			if (english[i] == '{' && i + 2 < english.size() && std::isdigit(static_cast<unsigned char>(english[i + 1])) && english[i + 2] == '}')
			{
				p.Pieces.push_back(piece);
				p.Holes.push_back(english[i + 1] - '0');
				piece.clear();
				i += 2;
			}
			else piece += english[i];
		}
		if (p.Holes.empty())
		{
			exact[english] = translated;
			folded.emplace(Lower(english), translated);
			return;
		}
		p.Pieces.push_back(piece);
		for (const auto& s : p.Pieces) p.Fixed += s.size();
		if (p.Fixed == 0) return;
		p.Translated = translated;
		// The one with the most fixed text is tried first: it says the most about what it matches.
		auto at = std::upper_bound(patterns.begin(), patterns.end(), p.Fixed, [](size_t n, const Pattern& q) { return n > q.Fixed; });
		patterns.insert(at, std::move(p));
	}

	const std::string& LanguageTable::Of(const std::string& english) const
	{
		if (Empty() || english.empty()) return english;
		auto known = answers.find(english);
		if (known != answers.end()) return known->second;
		std::string out;
		if (!HasLetters(english) || !Find(english, out, 0)) out = english;
		if (answers.size() >= MostAnswers) answers.clear();
		return answers.emplace(english, std::move(out)).first->second;
	}

	bool LanguageTable::Exact(const std::string& text, std::string& out) const
	{
		auto it = exact.find(text);
		if (it != exact.end()) { out = it->second; return true; }
		if (!Shouted(text)) return false;
		auto quiet = folded.find(Lower(text));
		if (quiet == folded.end()) return false;
		out = Upper(quiet->second);
		return true;
	}

	bool LanguageTable::Match(const Pattern& p, const std::string& text, std::string& out, int depth) const
	{
		const auto& first = p.Pieces.front();
		const auto& last = p.Pieces.back();
		if (text.size() < p.Fixed + p.Holes.size() || text.compare(0, first.size(), first) != 0
			|| text.compare(text.size() - last.size(), last.size(), last) != 0) return false;
		std::vector<std::string> parts(10);
		size_t at = first.size(), end = text.size() - last.size();
		for (size_t h = 0; h < p.Holes.size(); h++)
		{
			size_t stop = end;
			if (h + 1 < p.Holes.size())
			{
				const auto& next = p.Pieces[h + 1];
				if (next.empty()) return false;
				stop = text.find(next, at + 1);
				if (stop == std::string::npos || stop + next.size() > end) return false;
			}
			if (stop <= at) return false;
			std::string part = text.substr(at, stop - at), said;
			// A part never runs over a joint: that is another text beside this one.
			if (part.find("\xC2\xB7") != std::string::npos || part.find('\n') != std::string::npos) return false;
			parts[p.Holes[h]] = HasLetters(part) && Find(part, said, depth + 1) ? said : part;
			at = stop + p.Pieces[h + 1].size();
		}
		out.clear();
		for (size_t i = 0; i < p.Translated.size(); i++)
		{
			if (p.Translated[i] == '{' && i + 2 < p.Translated.size() && std::isdigit(static_cast<unsigned char>(p.Translated[i + 1])) && p.Translated[i + 2] == '}')
			{
				out += parts[p.Translated[i + 1] - '0'];
				i += 2;
			}
			else out += p.Translated[i];
		}
		return true;
	}

	bool LanguageTable::Find(const std::string& text, std::string& out, int depth) const
	{
		if (Exact(text, out)) return true;
		if (depth >= Deepest) return false;
		// Space round a text is layout, not language.
		size_t from = text.find_first_not_of(' '), to = text.find_last_not_of(' ');
		if (from == std::string::npos) return false;
		if (from > 0 || to + 1 < text.size())
		{
			std::string inside;
			if (!Find(text.substr(from, to - from + 1), inside, depth + 1)) return false;
			out = text.substr(0, from) + inside + text.substr(to + 1);
			return true;
		}
		for (const auto& p : patterns)
			if (Match(p, text, out, depth)) return true;
		for (const char* joint : { "\n", "\xC2\xB7", "    ", "  " })
		{
			const std::string by = joint;
			if (text.find(by) == std::string::npos) continue;
			bool any = false;
			out.clear();
			for (size_t at = 0;;)
			{
				size_t next = text.find(by, at);
				std::string piece = text.substr(at, next == std::string::npos ? std::string::npos : next - at), said;
				if (HasLetters(piece) && Find(piece, said, depth + 1)) { out += said; any = true; }
				else out += piece;
				if (next == std::string::npos) break;
				out += by;
				at = next + by.size();
			}
			return any;
		}
		if (Missed) Missed(text);
		return false;
	}
}
