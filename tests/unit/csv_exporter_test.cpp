#include <gtest/gtest.h>
#include <sstream>
#include <algorithm>
#include <locale>
#include <string>
#include "../../src/experiments/experiment_runner.h"
#include "../../src/metrics/metrics_collector.h"
#include "../../src/metrics/csv_exporter.h"

TEST(CSVExporterTest, WritesHeader) {

    std::ostringstream output;

    CSVExporter::writeHeader(output);

    std::string header = output.str();

    EXPECT_EQ(
        header.find("experiment_id,workload,scheduling_policy,"),
        0u
    );

    EXPECT_EQ(
        std::count(header.begin(), header.end(), ','),
        25
    );

    ASSERT_FALSE(header.empty());

    EXPECT_EQ(header.back(), '\n');
}

TEST(CSVExporterTest, WritesInitialMetrics) {

    ExperimentConfiguration config;

    config.experimentId = "EXP001";
    config.coreCount = 4;
    config.operationCount = 0;

    ExperimentMetrics metrics;

    metrics.coreCount = 4;

    std::ostringstream output;

    CSVExporter::writeRow(output, config, metrics);

    EXPECT_EQ(
        output.str(),
        "\"EXP001\",\"Random\",\"Sequential\",42,43,"
        "4,0,\"100;200;300;400\","
        "0,0,0,0,0,0,"
        "0,0,0,0,0,0,"
        "0,0,0,0,0,0\n"
    );
}

TEST(CSVExporterTest, WritesCollectedMetrics) {

    CoherenceManager manager(2);

    manager.read(0, 100);
    manager.read(1, 100);
    manager.write(0, 100, 50);
    manager.read(1, 100);
    manager.read(1, 100);

    ExperimentMetrics metrics =
        MetricsCollector::collect(manager);

    ExperimentConfiguration config;

    config.experimentId = "EXP002";
    config.coreCount = 2;
    config.operationCount = 5;
    config.addresses = {100};

    std::ostringstream output;

    CSVExporter::writeRow(output, config, metrics);

    EXPECT_EQ(
        output.str(),
        "\"EXP002\",\"Random\",\"Sequential\",42,43,"
        "2,5,\"100\","
        "5,1,3,1,0,2,3,"
        "0.40000000000000002,"
        "0.59999999999999998,"
        "3,0,1,4,1,1,"
        "0.80000000000000004,0.25,0.25\n"
    );
}

TEST(CSVExporterTest, EscapesCommas) {

    ExperimentConfiguration config;

    config.experimentId = "EXP,001";

    ExperimentMetrics metrics;

    std::ostringstream output;

    CSVExporter::writeRow(output, config, metrics);

    EXPECT_EQ(
        output.str().find("\"EXP,001\","),
        0u
    );
}

TEST(CSVExporterTest, EscapesQuotationMarks) {

    ExperimentConfiguration config;

    config.experimentId = "EXP\"001";

    ExperimentMetrics metrics;

    std::ostringstream output;

    CSVExporter::writeRow(output, config, metrics);

    EXPECT_EQ(
        output.str().find("\"EXP\"\"001\","),
        0u
    );
}

TEST(CSVExporterTest, EscapesNewlines) {

    ExperimentConfiguration config;

    config.experimentId = "EXP\n001";

    ExperimentMetrics metrics;

    std::ostringstream output;

    CSVExporter::writeRow(output, config, metrics);

    EXPECT_EQ(
        output.str().find("\"EXP\n001\","),
        0u
    );
}

TEST(CSVExporterTest, WritesMultipleRows) {

    ExperimentConfiguration config;

    config.coreCount = 4;
    config.operationCount = 0;

    ExperimentMetrics metrics;

    metrics.coreCount = 4;

    std::ostringstream output;

    CSVExporter::writeHeader(output);

    for (int i = 1; i <= 100; i++) {

        config.experimentId =
            "EXP" + std::to_string(i);

        CSVExporter::writeRow(
            output,
            config,
            metrics
        );
    }

    std::string csv = output.str();

    EXPECT_EQ(
        std::count(csv.begin(), csv.end(), '\n'),
        101
    );

    EXPECT_NE(
        csv.find("\"EXP1\","),
        std::string::npos
    );

    EXPECT_NE(
        csv.find("\"EXP100\","),
        std::string::npos
    );
}

TEST(CSVExporterTest, PreservesNumericalPrecision) {

    ExperimentConfiguration config;

    config.experimentId = "EXP001";
    config.coreCount = 2;
    config.operationCount = 3;

    ExperimentMetrics metrics;

    metrics.coreCount = 2;

    metrics.cacheStatistics.readHits = 1;
    metrics.cacheStatistics.readMisses = 2;

    std::ostringstream output;

    CSVExporter::writeRow(output, config, metrics);

    EXPECT_NE(
        output.str().find("0.33333333333333331"),
        std::string::npos
    );

    EXPECT_NE(
        output.str().find("0.66666666666666663"),
        std::string::npos
    );
}

namespace {

class CommaDecimal : public std::numpunct<char> {
protected:

    char do_decimal_point() const override {
        return ',';
    }
};

}

TEST(CSVExporterTest, HandlesDifferentLocales) {

    ExperimentConfiguration config;

    config.experimentId = "EXP001";
    config.coreCount = 2;
    config.operationCount = 4;

    ExperimentMetrics metrics;

    metrics.coreCount = 2;
    metrics.cacheStatistics.readHits = 3;
    metrics.cacheStatistics.readMisses = 1;

    std::ostringstream output;

    output.imbue(
        std::locale(
            std::locale::classic(),
            new CommaDecimal
        )
    );

    CSVExporter::writeRow(output, config, metrics);

    std::string csv = output.str();

    EXPECT_NE(
        csv.find(",0.75,0.25,"),
        std::string::npos
    );

    EXPECT_EQ(
        std::count(csv.begin(), csv.end(), ','),
        25
    );

    EXPECT_EQ(
        std::use_facet<std::numpunct<char>>(
            output.getloc()
        ).decimal_point(),
        ','
    );
}
TEST(CSVExporterTest, ExportsCustomConfiguration) {

    ExperimentConfiguration config;

    config.experimentId = "EXP100";
    config.coreCount = 8;
    config.operationCount = 5000;

    config.addresses = {100, 500, 900};

    config.workload =
        WorkloadPattern::Hotspot;

    config.schedulingPolicy =
        SchedulingPolicy::RoundRobin;

    config.workloadSeed = 123;
    config.schedulingSeed = 456;

    ExperimentMetrics metrics =
        ExperimentRunner::run(config);

    std::ostringstream output;

    CSVExporter::writeRow(output, config, metrics);

    EXPECT_EQ(
        output.str().find(
            "\"EXP100\",\"Hotspot\",\"RoundRobin\","
            "123,456,8,5000,\"100;500;900\","
        ),
        0u
    );

    std::string csv = output.str();

    EXPECT_EQ(
        std::count(csv.begin(), csv.end(), ','),
        25
    );
}
