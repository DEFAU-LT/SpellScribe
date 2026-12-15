#include "Test.h"

#include "core/StrainModel.h"

using core::StrainModel;
using core::StrainRules;

TEST(Strain_AttemptsAddUpToTheCap)
{
    const StrainRules rules{ 60.0f, 30.0f, 90.0f };
    StrainModel       m;
    CHECK(m.Add(rules, 40.0f) == StrainModel::Change::kStronger);
    CHECK_EQ(m.Penalty(rules), 40.0f);
    CHECK(m.Add(rules, 40.0f) == StrainModel::Change::kStronger);
    CHECK_EQ(m.Penalty(rules), 80.0f);
    CHECK(m.Add(rules, 40.0f) == StrainModel::Change::kStronger);  // attempts alone never exhaust
    CHECK_EQ(m.Penalty(rules), 90.0f);
}

TEST(Strain_OnlyRunningOutExhausts)
{
    const StrainRules rules{ 60.0f, 30.0f, 90.0f };
    StrainModel       m;
    m.Add(rules, 10.0f);
    CHECK(m.Exhaust(rules) == StrainModel::Change::kExhausted);
    CHECK_EQ(m.Penalty(rules), 100.0f);
    CHECK(m.Exhaust(rules) == StrainModel::Change::kNone);     // already
    CHECK(m.Add(rules, 10.0f) == StrainModel::Change::kNone);  // while exhausted: the rest starts over
    CHECK(m.Tick(rules, 59.0f) == StrainModel::Change::kNone);
    CHECK_EQ(m.Penalty(rules), 100.0f);
    CHECK(m.Tick(rules, 2.0f) == StrainModel::Change::kCleared);
    CHECK_EQ(m.Penalty(rules), 0.0f);
    StrainModel fresh;  // exhausted with no strain before: still times out
    fresh.Exhaust(rules);
    CHECK(fresh.Tick(rules, 61.0f) == StrainModel::Change::kCleared);
}

TEST(Strain_FadesOldestFirst)
{
    const StrainRules rules{ 60.0f, 30.0f, 90.0f };
    StrainModel       m;
    m.Add(rules, 10.0f);
    m.Add(rules, 25.0f);
    CHECK_EQ(m.Penalty(rules), 35.0f);
    CHECK(m.Tick(rules, 29.0f) == StrainModel::Change::kNone);
    CHECK(m.Tick(rules, 1.0f) == StrainModel::Change::kWeaker);
    CHECK_EQ(m.Penalty(rules), 25.0f);
    m.Add(rules, 5.0f);  // an attempt restarts the fading
    CHECK(m.Tick(rules, 29.0f) == StrainModel::Change::kNone);
    CHECK(m.Tick(rules, 1.0f) == StrainModel::Change::kWeaker);
    CHECK_EQ(m.Penalty(rules), 5.0f);
    CHECK(m.Tick(rules, 30.0f) == StrainModel::Change::kCleared);
    CHECK_EQ(m.Penalty(rules), 0.0f);
    CHECK(m.Tick(rules, 100.0f) == StrainModel::Change::kNone);
}
