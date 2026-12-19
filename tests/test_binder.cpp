// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Patrick Lavoie
// https://github.com/lavoiepatrick/cxxopts-helper

#include <catch2/catch_test_macros.hpp>
#include <cxxopts_helper/CxxoptsHelper.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <vector>

namespace
{
struct TempDir
{
	std::filesystem::path path;

	explicit TempDir( const std::string& name )
		: path( std::filesystem::temp_directory_path( ) / name )
	{
		std::filesystem::remove_all( path );
		std::filesystem::create_directories( path );
	}

	~TempDir( )
	{
		std::error_code ec;
		std::filesystem::remove_all( path, ec );
	}

	TempDir( const TempDir& ) = delete;
	TempDir& operator=( const TempDir& ) = delete;
};

void writeFile( const std::filesystem::path& filePath, const std::string& content )
{
	std::ofstream out( filePath );
	REQUIRE( out.good( ) );
	out << content;
}
}  // namespace

TEST_CASE( "Binder parses multiple C++ types from argc/argv", "[binder][types]" )
{
	struct Config
	{
		std::string name;
		int count = 1;
		double ratio = 0.5;
		bool verbose = false;
		std::optional< std::string > tag;
		std::vector< std::string > items;
		std::vector< int > ids;
		std::filesystem::path outputPath;
		std::chrono::year_month_day date { };
		std::chrono::system_clock::time_point timestamp { };
		std::chrono::seconds timeout { 0 };
	};

	Config cfg;
	cxxopts::Options opts( "testapp", "Type binding test" );
	cxxopts_helper::Binder binder( opts,
								   {
									   { "n,name", "Name (required)", cfg.name },
									   { "c,count", "Count", cfg.count },
									   { "r,ratio", "Ratio", cfg.ratio },
									   { "v,verbose", "Verbose", cfg.verbose },
									   { "t,tag", "Optional tag", cfg.tag },
									   { "items", "String items", cfg.items },
									   { "ids", "Integer IDs", cfg.ids },
									   { "o,output", "Output path", cfg.outputPath },
									   { "d,date", "Date", cfg.date },
									   { "ts", "Timestamp", cfg.timestamp },
									   { "timeout", "Timeout seconds", cfg.timeout },
								   } );

	const char* argv[] = {
		"testapp",
		"--name=demo",
		"-c",
		"42",
		"-r",
		"2.75",
		"-v",
		"--tag",
		"alpha",
		"--items",
		"one,two,three",
		"--ids",
		"10,20,30",
		"--output",
		"/tmp/out.txt",
		"--date",
		"2026-12-18",
		"--ts",
		"2026-12-18T14:30:00",
		"--timeout",
		"90",
	};
	const int argc = static_cast< int >( std::size( argv ) );

	binder.parse( argc, argv );

	REQUIRE( cfg.name == "demo" );
	REQUIRE( cfg.count == 42 );
	REQUIRE( cfg.ratio == 2.75 );
	REQUIRE( cfg.verbose == true );
	REQUIRE( cfg.tag.has_value( ) );
	REQUIRE( *cfg.tag == "alpha" );
	REQUIRE( cfg.items == std::vector< std::string > { "one", "two", "three" } );
	REQUIRE( cfg.ids == std::vector< int > { 10, 20, 30 } );
	REQUIRE( cfg.outputPath == std::filesystem::path( "/tmp/out.txt" ) );
	REQUIRE( cfg.date == ( std::chrono::year { 2026 } / std::chrono::December / 18 ) );
	REQUIRE( cfg.timeout == std::chrono::seconds { 90 } );
	REQUIRE( cfg.timestamp != std::chrono::system_clock::time_point { } );
}

TEST_CASE( "Binder loads .args file and allows argc/argv overrides", "[binder][args]" )
{
	TempDir tmp( "cxxopts_helper_test_args" );
	const auto argsFile = tmp.path / "app.args";
	writeFile( argsFile,
			   "--name=from_args\n"
			   "--count=7\n"
			   "--items=a,b\n"
			   "--date=20260105\n"
			   "--verbose\n" );

	struct Config
	{
		std::string name;
		int count = 0;
		bool verbose = false;
		std::vector< std::string > items;
		std::chrono::year_month_day date { };
		std::string config;
	};

	Config cfg;
	cxxopts::Options opts( "app", "Args file test" );
	cxxopts_helper::Binder binder( opts,
								   {
									   { "n,name", "Name", cfg.name },
									   { "c,count", "Count", cfg.count },
									   { "v,verbose", "Verbose", cfg.verbose },
									   { "items", "Items", cfg.items },
									   { "d,date", "Date", cfg.date },
									   { "config", "Config file", cfg.config },
								   } );
	binder.setConfigNames( { "--config" } );

	const std::string configArg = argsFile.string( );
	const char* argv[] = {
		"app",
		"--config",
		configArg.c_str( ),
		"--count=99",
	};
	binder.parse( static_cast< int >( std::size( argv ) ), argv );

	REQUIRE( cfg.name == "from_args" );
	REQUIRE( cfg.count == 99 );  // CLI overrides .args
	REQUIRE( cfg.verbose == true );
	REQUIRE( cfg.items == std::vector< std::string > { "a", "b" } );
	REQUIRE( cfg.date == ( std::chrono::year { 2026 } / std::chrono::January / 5 ) );
}

TEST_CASE( "Binder loads .yaml and .yml files and allows argc/argv overrides", "[binder][yaml]" )
{
	TempDir tmp( "cxxopts_helper_test_yaml" );
	const auto yamlFile = tmp.path / "settings.yaml";
	writeFile( yamlFile,
			   "name: from_yaml\n"
			   "count: 15\n"
			   "verbose: true\n"
			   "output: /var/log/app.log\n"
			   "items: x,y\n" );

	const auto ymlFile = tmp.path / "myapp.yml";
	writeFile( ymlFile,
			   "name: from_auto_yml\n"
			   "count: 33\n" );

	struct Config
	{
		std::string name;
		int count = 0;
		bool verbose = false;
		std::filesystem::path output;
		std::vector< std::string > items;
		std::string config;
	};

	SECTION( "Explicit --config .yaml file" )
	{
		Config cfg;
		cxxopts::Options opts( "myapp", "YAML test" );
		cxxopts_helper::Binder binder( opts,
									   {
										   { "n,name", "Name", cfg.name },
										   { "c,count", "Count", cfg.count },
										   { "v,verbose", "Verbose", cfg.verbose },
										   { "o,output", "Output", cfg.output },
										   { "items", "Items", cfg.items },
										   { "config", "Config file", cfg.config },
									   } );
		binder.setConfigNames( { "--config" } );

		const std::string cfgPath = yamlFile.string( );
		const char* argv[] = {
			"myapp",
			"--config",
			cfgPath.c_str( ),
			"--name=cli_override",
		};
		binder.parse( static_cast< int >( std::size( argv ) ), argv );

		REQUIRE( cfg.name == "cli_override" );  // CLI overrides .yaml
		REQUIRE( cfg.count == 15 );
		REQUIRE( cfg.verbose == true );
		REQUIRE( cfg.output == std::filesystem::path( "/var/log/app.log" ) );
		REQUIRE( cfg.items == std::vector< std::string > { "x", "y" } );
	}

	SECTION( "Auto-loaded .yml next to argv[0]" )
	{
		Config cfg;
		cxxopts::Options opts( "myapp", "Auto YML test" );
		cxxopts_helper::Binder binder( opts,
									   {
										   { "n,name", "Name", cfg.name },
										   { "c,count", "Count", cfg.count },
									   } );

		const std::string fakeExe = ( tmp.path / "myapp" ).string( );
		const char* argv[] = { fakeExe.c_str( ) };
		binder.parse( 1, argv );

		REQUIRE( cfg.name == "from_auto_yml" );
		REQUIRE( cfg.count == 33 );
	}
}

TEST_CASE( "Chrono parsers reject invalid input", "[binder][errors]" )
{
	std::chrono::year_month_day ymd { };
	REQUIRE_THROWS_AS( cxxopts::values::parse_value( "not-a-date", ymd ),
					   cxxopts::exceptions::parsing );

	std::chrono::system_clock::time_point tp { };
	REQUIRE_THROWS_AS( cxxopts::values::parse_value( "bad-ts", tp ), cxxopts::exceptions::parsing );

	std::chrono::seconds sec { 0 };
	REQUIRE_THROWS_AS( cxxopts::values::parse_value( "abc", sec ), cxxopts::exceptions::parsing );
}
