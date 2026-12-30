// json.h         reads the small replies of a server, and puts text into quotes for a question to it. No other library.
#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace soundverse
{
/** One value of a JSON text. Whatever isn't there reads as Nothing: J["song"]["title"] never fails. */
class Json
{
public:
	enum class Is : uint8_t { Nothing, Truth, Number, Text, List, Table };
	Is Kind = Is::Nothing;
	bool bTrue = false;
	double Number = 0.0;
	std::string Text;
	std::vector<Json> Items;               // of a list, or of a table
	std::vector<std::string> Names;        // of a table: the name of each item

	/** False, and To left as it was, when this isn't one whole JSON value. */
	static bool Read(const char* P, size_t Size, Json& To)
	{
		Reader R { P, P + Size }; Json J;
		if (!P || !R.Value(J, 0)) { return false; }
		R.Skip();
		if (R.At != R.End) { return false; }
		To = std::move(J);
		return true;
	}

	const Json& operator[](const char* Name) const { for (size_t I = 0; I < Names.size(); ++I) { if (Names[I] == Name) { return Items[I]; } } return None(); }
	size_t Count() const { return Kind == Is::List ? Items.size() : 0; }
	std::string Str(const char* Name) const { const Json& J = (*this)[Name]; return J.Kind == Is::Text ? J.Text : std::string(); }
	double Num(const char* Name, double Else = 0.0) const { const Json& J = (*this)[Name]; return J.Kind == Is::Number ? J.Number : Else; }

	static std::string Quote(const std::string& S)
	{
		std::string Out = "\"";
		for (const char C : S)
		{
			if (C == '"' || C == '\\') { Out += '\\'; Out += C; }
			else if (static_cast<unsigned char>(C) < 0x20) { const char* Hex = "0123456789abcdef"; Out += "\\u00"; Out += Hex[(C >> 4) & 15]; Out += Hex[C & 15]; }
			else { Out += C; }
		}
		return Out += '"';
	}

private:
	static const Json& None() { static const Json J; return J; }

	struct Reader
	{
		const char* At; const char* End;

		void Skip() { while (At < End && (*At == ' ' || *At == '\t' || *At == '\n' || *At == '\r')) { ++At; } }
		bool Word(const char* W) { const char* P = At; for (; *W; ++W, ++P) { if (P >= End || *P != *W) { return false; } } At = P; return true; }
		bool Value(Json& J, int Deep)
		{
			Skip();
			if (At >= End || Deep > 32) { return false; }
			switch (*At)
			{
			case '{': J.Kind = Is::Table; return Many(J, '}', Deep);
			case '[': J.Kind = Is::List; return Many(J, ']', Deep);
			case '"': J.Kind = Is::Text; return String(J.Text);
			case 't': J.Kind = Is::Truth; J.bTrue = true; return Word("true");
			case 'f': J.Kind = Is::Truth; return Word("false");
			case 'n': return Word("null");
			default: J.Kind = Is::Number; return Figure(J.Number);
			}
		}
		bool Many(Json& J, char Close, int Deep)
		{
			++At; Skip();
			if (At < End && *At == Close) { ++At; return true; }
			while (true)
			{
				if (Close == '}')
				{
					Skip(); std::string Name;
					if (At >= End || *At != '"' || !String(Name)) { return false; }
					Skip();
					if (At >= End || *At++ != ':') { return false; }
					J.Names.push_back(std::move(Name));
				}
				J.Items.emplace_back();
				if (!Value(J.Items.back(), Deep + 1)) { return false; }
				Skip();
				if (At >= End) { return false; }
				const char C = *At++;
				if (C == Close) { return true; }
				if (C != ',') { return false; }
			}
		}
		// By hand, because the ready-made ones read a comma for a point in some countries.
		bool Digits(double& To, int& Count) { for (Count = 0; At < End && *At >= '0' && *At <= '9'; ++At, ++Count) { To = To * 10.0 + (*At - '0'); } return Count > 0; }
		bool Figure(double& To)
		{
			const bool bLess = *At == '-'; if (bLess) { ++At; }
			double N = 0.0, Power = 0.0; int Count = 0, Behind = 0;
			const bool bNought = At < End && *At == '0';
			if (!Digits(N, Count) || (bNought && Count > 1)) { return false; }
			if (At < End && *At == '.') { ++At; if (!Digits(N, Behind)) { return false; } }
			if (At < End && (*At == 'e' || *At == 'E'))
			{
				++At; const bool bDown = At < End && *At == '-';
				if (At < End && (*At == '-' || *At == '+')) { ++At; }
				if (!Digits(Power, Count)) { return false; }
				if (bDown) { Power = -Power; }
			}
			N *= std::pow(10.0, Power - Behind); To = std::isfinite(N) ? (bLess ? -N : N) : 0.0;
			return true;
		}
		bool Four(uint32_t& To)
		{
			To = 0;
			for (int I = 0; I < 4; ++I, ++At)
			{
				if (At >= End) { return false; }
				const char C = *At;
				const int V = C >= '0' && C <= '9' ? C - '0' : C >= 'a' && C <= 'f' ? C - 'a' + 10 : C >= 'A' && C <= 'F' ? C - 'A' + 10 : -1;
				if (V < 0) { return false; }
				To = To * 16 + static_cast<uint32_t>(V);
			}
			return true;
		}
		static void Put(std::string& To, uint32_t U)
		{
			if (U < 0x80) { To += static_cast<char>(U); return; }
			const int More = U < 0x800 ? 1 : U < 0x10000 ? 2 : 3;
			To += static_cast<char>((More == 1 ? 0xC0u : More == 2 ? 0xE0u : 0xF0u) | (U >> (6 * More)));
			for (int I = More - 1; I >= 0; --I) { To += static_cast<char>(0x80 | ((U >> (6 * I)) & 0x3F)); }
		}
		bool String(std::string& To)
		{
			for (++At; At < End; )
			{
				const char C = *At++;
				if (C == '"') { return true; }
				if (C != '\\') { To += C; continue; }
				if (At >= End) { return false; }
				switch (const char E = *At++; E)
				{
				case 'n': To += '\n'; break;
				case 't': To += '\t'; break;
				case 'r': To += '\r'; break;
				case 'b': To += '\b'; break;
				case 'f': To += '\f'; break;
				case 'u':
				{
					uint32_t U = 0, Low = 0;
					if (!Four(U)) { return false; }
					if (U >= 0xD800 && U < 0xDC00)      // the first half of one far up
					{
						if (!Word("\\u") || !Four(Low) || Low < 0xDC00 || Low > 0xDFFF) { return false; }
						U = 0x10000 + ((U - 0xD800) << 10) + (Low - 0xDC00);
					}
					else if (U >= 0xDC00 && U < 0xE000) { return false; }
					Put(To, U); break;
				}
				case '"': case '\\': case '/': To += E; break;
				default: return false;
				}
			}
			return false;
		}
	};
};
} // namespace soundverse
