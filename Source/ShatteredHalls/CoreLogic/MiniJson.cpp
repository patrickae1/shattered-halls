#include "CoreLogic/MiniJson.h"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <sstream>

namespace ShatteredCore
{

namespace
{

class FParser
{
public:
    explicit FParser(const std::string& In) : Src(In) {}

    bool Parse(JsonValue& Out, std::string& OutError)
    {
        SkipWS();
        if (!ParseValue(Out, OutError)) return false;
        SkipWS();
        if (Pos != Src.size())
        {
            OutError = "Unexpected trailing data at offset " + std::to_string(Pos);
            return false;
        }
        return true;
    }

private:
    const std::string& Src;
    size_t Pos = 0;

    void SkipWS()
    {
        while (Pos < Src.size() && std::isspace(static_cast<unsigned char>(Src[Pos])))
        {
            ++Pos;
        }
    }

    bool ParseValue(JsonValue& Out, std::string& Err)
    {
        SkipWS();
        if (Pos >= Src.size()) { Err = "Unexpected end of JSON"; return false; }
        const char C = Src[Pos];
        if (C == '{') return ParseObject(Out, Err);
        if (C == '[') return ParseArray(Out, Err);
        if (C == '"')
        {
            Out.Type = JsonValue::EType::String;
            return ParseString(Out.StrVal, Err);
        }
        if (C == 't' && Src.compare(Pos, 4, "true") == 0) { Pos += 4; Out = JsonValue::MakeBool(true); return true; }
        if (C == 'f' && Src.compare(Pos, 5, "false") == 0) { Pos += 5; Out = JsonValue::MakeBool(false); return true; }
        if (C == 'n' && Src.compare(Pos, 4, "null") == 0) { Pos += 4; Out = JsonValue::MakeNull(); return true; }
        if (C == '-' || std::isdigit(static_cast<unsigned char>(C))) return ParseNumber(Out, Err);
        Err = std::string("Unexpected character '") + C + "' at offset " + std::to_string(Pos);
        return false;
    }

    bool ParseString(std::string& Out, std::string& Err)
    {
        if (Pos >= Src.size() || Src[Pos] != '"') { Err = "Expected '\"'"; return false; }
        ++Pos;
        Out.clear();
        while (Pos < Src.size())
        {
            char C = Src[Pos++];
            if (C == '"') return true;
            if (C == '\\')
            {
                if (Pos >= Src.size()) { Err = "Unterminated escape"; return false; }
                char Esc = Src[Pos++];
                switch (Esc)
                {
                    case '"': Out.push_back('"'); break;
                    case '\\': Out.push_back('\\'); break;
                    case '/': Out.push_back('/'); break;
                    case 'b': Out.push_back('\b'); break;
                    case 'f': Out.push_back('\f'); break;
                    case 'n': Out.push_back('\n'); break;
                    case 'r': Out.push_back('\r'); break;
                    case 't': Out.push_back('\t'); break;
                    case 'u':
                        if (Pos + 4 > Src.size()) { Err = "Invalid unicode escape"; return false; }
                        Pos += 4;
                        Out.push_back('?');
                        break;
                    default: Out.push_back(Esc); break;
                }
            }
            else
            {
                Out.push_back(C);
            }
        }
        Err = "Unterminated string";
        return false;
    }

    bool ParseNumber(JsonValue& Out, std::string& Err)
    {
        const char* Start = Src.c_str() + Pos;
        char* EndPtr = nullptr;
        double Val = std::strtod(Start, &EndPtr);
        if (EndPtr == Start) { Err = "Invalid number at offset " + std::to_string(Pos); return false; }
        Pos = static_cast<size_t>(EndPtr - Src.c_str());
        Out = JsonValue::MakeNumber(Val);
        return true;
    }

    bool ParseArray(JsonValue& Out, std::string& Err)
    {
        ++Pos;
        Out = JsonValue::MakeArray();
        SkipWS();
        if (Pos < Src.size() && Src[Pos] == ']') { ++Pos; return true; }
        while (Pos < Src.size())
        {
            JsonValue Elem;
            if (!ParseValue(Elem, Err)) return false;
            Out.ArrVal.push_back(std::move(Elem));
            SkipWS();
            if (Pos < Src.size() && Src[Pos] == ',') { ++Pos; continue; }
            if (Pos < Src.size() && Src[Pos] == ']') { ++Pos; return true; }
            Err = "Expected ',' or ']' in array at offset " + std::to_string(Pos);
            return false;
        }
        Err = "Unterminated array";
        return false;
    }

    bool ParseObject(JsonValue& Out, std::string& Err)
    {
        ++Pos;
        Out = JsonValue::MakeObject();
        SkipWS();
        if (Pos < Src.size() && Src[Pos] == '}') { ++Pos; return true; }
        while (Pos < Src.size())
        {
            SkipWS();
            std::string Key;
            if (!ParseString(Key, Err)) return false;
            SkipWS();
            if (Pos >= Src.size() || Src[Pos] != ':') { Err = "Expected ':' after object key"; return false; }
            ++Pos;
            JsonValue Val;
            if (!ParseValue(Val, Err)) return false;
            Out.ObjVal[Key] = std::move(Val);
            SkipWS();
            if (Pos < Src.size() && Src[Pos] == ',') { ++Pos; continue; }
            if (Pos < Src.size() && Src[Pos] == '}') { ++Pos; return true; }
            Err = "Expected ',' or '}' in object at offset " + std::to_string(Pos);
            return false;
        }
        Err = "Unterminated object";
        return false;
    }
};

void WriteEscaped(std::ostringstream& Out, const std::string& S)
{
    Out << '"';
    for (unsigned char C : S)
    {
        switch (C)
        {
            case '"': Out << "\\\""; break;
            case '\\': Out << "\\\\"; break;
            case '\b': Out << "\\b"; break;
            case '\f': Out << "\\f"; break;
            case '\n': Out << "\\n"; break;
            case '\r': Out << "\\r"; break;
            case '\t': Out << "\\t"; break;
            default: Out << static_cast<char>(C); break;
        }
    }
    Out << '"';
}

void WriteValue(std::ostringstream& Out, const JsonValue& V, bool bPretty, int Depth)
{
    auto Indent = [&](int D)
    {
        if (bPretty)
        {
            for (int I = 0; I < D; ++I) Out << "  ";
        }
    };

    switch (V.Type)
    {
        case JsonValue::EType::Null: Out << "null"; break;
        case JsonValue::EType::Bool: Out << (V.BoolVal ? "true" : "false"); break;
        case JsonValue::EType::Number:
        {
            char Buf[64];
            std::snprintf(Buf, sizeof(Buf), "%.6g", V.NumVal);
            Out << Buf;
            break;
        }
        case JsonValue::EType::String: WriteEscaped(Out, V.StrVal); break;
        case JsonValue::EType::Array:
        {
            Out << '[';
            if (!V.ArrVal.empty())
            {
                if (bPretty) Out << '\n';
                for (size_t I = 0; I < V.ArrVal.size(); ++I)
                {
                    Indent(Depth + 1);
                    WriteValue(Out, V.ArrVal[I], bPretty, Depth + 1);
                    if (I + 1 < V.ArrVal.size()) Out << ',';
                    if (bPretty) Out << '\n';
                }
                Indent(Depth);
            }
            Out << ']';
            break;
        }
        case JsonValue::EType::Object:
        {
            Out << '{';
            if (!V.ObjVal.empty())
            {
                if (bPretty) Out << '\n';
                size_t Idx = 0;
                for (const auto& Pair : V.ObjVal)
                {
                    Indent(Depth + 1);
                    WriteEscaped(Out, Pair.first);
                    Out << (bPretty ? ": " : ":");
                    WriteValue(Out, Pair.second, bPretty, Depth + 1);
                    if (++Idx < V.ObjVal.size()) Out << ',';
                    if (bPretty) Out << '\n';
                }
                Indent(Depth);
            }
            Out << '}';
            break;
        }
    }
}

} // namespace

bool ParseJson(const std::string& Text, JsonValue& OutRoot, std::string& OutError)
{
    FParser P(Text);
    return P.Parse(OutRoot, OutError);
}

std::string WriteJson(const JsonValue& Root, bool bPretty)
{
    std::ostringstream Out;
    WriteValue(Out, Root, bPretty, 0);
    return Out.str();
}

} // namespace ShatteredCore
