#pragma once
// US-T1248: what the interface's English is called in another language. The English text itself is the key, so a screen is
// written as it always was and a text no table holds is shown in English. A key may hold {0}, {1}...: the parts of the text
// that change (a number, a ship's name), each looked up in turn and put where the translation wants it. A text made of
// several, on lines or either side of a dot, is looked up piece by piece.

#include "Cs/Cs.h"

#include <functional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace SpaceGod::Core
{
	class SPACEGODCORE_API LanguageTable
	{
	public:
		void Clear();
		/// Adds one text and its translation; an empty one of either is ignored.
		void Add(const std::string& english, const std::string& translated);
		bool Empty() const { return exact.empty() && patterns.empty(); }
		size_t Count() const { return exact.size() + patterns.size(); }
		/// The text in this language, or as it is. Answers are remembered, so a label drawn every frame costs one lookup.
		const std::string& Of(const std::string& english) const;
		/// Hears of every text (or piece of one) no entry answers, once each, for making a table.
		std::function<void(const std::string&)> Missed;

	private:
		struct Pattern
		{
			std::vector<std::string> Pieces;               // the fixed text round the holes, one more than there are holes
			std::vector<int> Holes;                        // each hole's number, in the English order
			std::string Translated;
			size_t Fixed = 0;
		};
		bool Find(const std::string& text, std::string& out, int depth) const;
		bool Exact(const std::string& text, std::string& out) const;
		bool Match(const Pattern& p, const std::string& text, std::string& out, int depth) const;

		std::unordered_map<std::string, std::string> exact, folded;
		std::vector<Pattern> patterns;
		mutable std::unordered_map<std::string, std::string> answers;
	};
}
