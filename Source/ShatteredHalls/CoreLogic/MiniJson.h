#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace ShatteredCore
{

class JsonValue
{
public:
    enum class EType
    {
        Null,
        Bool,
        Number,
        String,
        Array,
        Object
    };

    EType Type = EType::Null;
    bool BoolVal = false;
    double NumVal = 0.0;
    std::string StrVal;
    std::vector<JsonValue> ArrVal;
    std::map<std::string, JsonValue> ObjVal;

    static JsonValue MakeNull() { return JsonValue{}; }
    static JsonValue MakeBool(bool V) { JsonValue J; J.Type = EType::Bool; J.BoolVal = V; return J; }
    static JsonValue MakeNumber(double V) { JsonValue J; J.Type = EType::Number; J.NumVal = V; return J; }
    static JsonValue MakeString(const std::string& V) { JsonValue J; J.Type = EType::String; J.StrVal = V; return J; }
    static JsonValue MakeArray() { JsonValue J; J.Type = EType::Array; return J; }
    static JsonValue MakeObject() { JsonValue J; J.Type = EType::Object; return J; }

    bool IsObject() const { return Type == EType::Object; }
    bool IsArray() const { return Type == EType::Array; }
    bool Has(const std::string& Key) const { return Type == EType::Object && ObjVal.find(Key) != ObjVal.end(); }

    const JsonValue* Get(const std::string& Key) const
    {
        if (Type != EType::Object) return nullptr;
        auto It = ObjVal.find(Key);
        return It != ObjVal.end() ? &It->second : nullptr;
    }

    std::string GetString(const std::string& Key, const std::string& Default = "") const
    {
        const JsonValue* V = Get(Key);
        return (V && V->Type == EType::String) ? V->StrVal : Default;
    }

    double GetNumber(const std::string& Key, double Default = 0.0) const
    {
        const JsonValue* V = Get(Key);
        return (V && V->Type == EType::Number) ? V->NumVal : Default;
    }

    int32_t GetInt(const std::string& Key, int32_t Default = 0) const
    {
        return static_cast<int32_t>(GetNumber(Key, static_cast<double>(Default)));
    }

    bool GetBool(const std::string& Key, bool Default = false) const
    {
        const JsonValue* V = Get(Key);
        return (V && V->Type == EType::Bool) ? V->BoolVal : Default;
    }
};

bool ParseJson(const std::string& Text, JsonValue& OutRoot, std::string& OutError);
std::string WriteJson(const JsonValue& Root, bool bPretty = true);

} // namespace ShatteredCore
