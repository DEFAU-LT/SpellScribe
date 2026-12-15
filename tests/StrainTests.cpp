#include "Test.h"

#include "core/StrainModel.h"

using core::StrainModel;
using core::StrainRules;

TEST(Strain_StacksThenExhausts)
{
    const StrainRules rules{ 40.0f, 60.0f, 30.0f };
    StrainModel       m;
    CHECK(m.Add(rules) == StrainModel::Change::kStronger);
    CHECK_EQ(m.Penalty(rules), 40.0f);
    CHECK(m.Add(rules) == StrainModel::Change::kStronger);
    CHECK_EQ(m.Penalty(rules), 80.0f);
    CHECK(m.Add(rules) == StrainModel::Change::kExhausted);  // 120% -> 100%, locked
    CHECK_EQ(m.Penalty(rules), 100.0f);
    CHECK(m.Add(rules) == StrainModel::Change::kNone);  // while exhausted: the rest starts over
    CHECK(m.Tick(rules, 59.0f) == StrainModel::Change::kNone);
    CHECK_EQ(m.Penalty(rules), 100.0f);
    CHECK(m.Tick(rules, 2.0f) == StrainModel::Change::kCleared);
    CHECK_EQ(m.Penalty(rules), 0.0f);
}

TEST(Strain_FadesOneStackAtATime)
{
    const StrainRules rules{ 15.0f, 60.0f, 30.0f };
    StrainModel       m;
    m.Add(rules);
    m.Add(rules);
    CHECK_EQ(m.Penalty(rules), 30.0f);
    CHECK(m.Tick(rules, 29.0f) == StrainModel::Change::kNone);
    CHECK(m.Tick(rules, 1.0f) == StrainModel::Change::kWeaker);
    CHECK_EQ(m.Penalty(rules), 15.0f);
    m.Add(rules);  // an attempt restarts the fading
    CHECK(m.Tick(rules, 29.0f) == StrainModel::Change::kNone);
    CHECK(m.Tick(rules, 1.0f) == StrainModel::Change::kWeaker);
    CHECK(m.Tick(rules, 30.0f) == StrainModel::Change::kCleared);
    CHECK_EQ(m.Penalty(rules), 0.0f);
    CHECK(m.Tick(rules, 100.0f) == StrainModel::Change::kNone);
}
