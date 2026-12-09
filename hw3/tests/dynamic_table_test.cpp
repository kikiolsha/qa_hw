#include "pages/dynamic_table_page.hpp"
#include "reporting/allure_reporter.hpp"
#include "support/browser_fixture.hpp"

#include <gtest/gtest.h>

namespace qa::web {
namespace {

class DynamicTable : public BrowserFixture {};

TEST_F(DynamicTable, ChromeCpuMatchesReferenceAcrossReloads) {
  const DynamicTablePage page{Browser(), Config().site_url_};
  for (int reload = 0; reload < 3; ++reload) {
    SCOPED_TRACE(reload);
    Require(page.Open());
    const auto cpu = Require(page.ChromeCpu());
    const auto reference = Require(page.ReferenceCpu());
    const bool matches = !cpu.empty() && cpu == reference;
    reporting::AllureReporter::RecordStep("Compare Chrome CPU with reference label", matches);
    EXPECT_FALSE(cpu.empty());
    EXPECT_EQ(cpu, reference);
  }
}

}  // namespace
}  // namespace qa::web
