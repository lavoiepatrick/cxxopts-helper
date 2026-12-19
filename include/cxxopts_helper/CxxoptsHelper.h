// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Patrick Lavoie
// https://github.com/lavoiepatrick/cxxopts-helper

#pragma once

#include <chrono>
#include <filesystem>
#include <iostream>

// Must be declared before cxxopts is included
namespace cxxopts::values
{
void parse_value( const std::string& text, std::filesystem::path& p );
void parse_value( const std::string& text, std::chrono::year_month_day& ymd );
void parse_value( const std::string& text, std::chrono::system_clock::time_point& tp );
void parse_value( const std::string& text, std::chrono::seconds& s );
}  // namespace cxxopts::values

#include <cxxopts.hpp>

#include <chrono>
#include <fstream>
#if __has_include( <fkYAML/node.hpp>)
	#include <fkYAML/node.hpp>
#endif

/*
struct Config
{
	std::string input;  // required
	int threads = 4;    // default
	std::optional<std::string> output; // optional
	bool verbose = false;
	bool help = false;
	bool version = false;
};

int main( int argc, char** argv )
{
	MyConfig cfg;
	cxxopts::Options opts( "myapp", "Demo app" );

	cxxopts_helper::Binder binder( opts,
					{ { "input", "Input file (required)", cfg.input },
					  { "threads", "Threads", cfg.threads },
					  { "output", "Output file (optional)", cfg.output },
					  { "verbose", "Verbose flag", cfg.verbose },
					  { "help", "Show help", cfg.help },
					  { "version", "Show version", cfg.version } } );

	binder.bind( );
	binder.parse( argc, argv );

	if (cfg.help)
	{
		std::cout << opts.help() << "\n";
		return 0;
	}

	if (cfg.version)
	{
		std::cout << "myapp 1.0.0\n";
		return 0;
	}

	std::cout << "input=" << cfg.input << " threads=" << cfg.threads
			<< " verbose=" << std::boolalpha << cfg.verbose << "\n";

	return EXIT_SUCCESS;
}
*/

namespace cxxopts::values
{
#if 0  // already defined in cssopts.hpp
inline void parse_value( const std::string& text, std::filesystem::path& p )
{
	p = std::filesystem::path( text );
}
#endif

inline void parse_value( const std::string& text, std::chrono::year_month_day& ymd )
{
	using namespace std::chrono;
	std::tm tm = { };
	std::istringstream ss( text );
	for( const char* fmt: { "%Y%m%d", "%Y-%m-%d" } )
	{
		ss.clear( );
		ss.str( text );
		ss >> std::get_time( &tm, fmt );
		if( !ss.fail( ) )
		{
			ymd = year { tm.tm_year + 1900 } / ( tm.tm_mon + 1 ) / tm.tm_mday;
			return;
		}
	}
	throw cxxopts::exceptions::parsing( "Invalid date format: " + text );
}

inline void parse_value( const std::string& text, std::chrono::system_clock::time_point& tp )
{
	using namespace std::chrono;
	std::tm tm = { };
	std::istringstream ss( text );
	for( const char* fmt: { "%Y-%m-%dT%H:%M", "%Y-%m-%dT%H:%M:%S", "%Y-%m-%d %H:%M:%S" } )
	{
		ss.clear( );
		ss.str( text );
		ss >> std::get_time( &tm, fmt );
		if( !ss.fail( ) )
		{
			std::time_t t = std::mktime( &tm );
			tp = system_clock::from_time_t( t );
			return;
		}
	}
	throw cxxopts::exceptions::parsing( "Invalid datetime format: " + text );
}

inline void parse_value( const std::string& text, std::chrono::seconds& s )
{
	try
	{
		s = std::chrono::seconds( std::stoll( text ) );
	}
	catch( const std::exception& )
	{
		throw cxxopts::exceptions::parsing( "Invalid integer for seconds: " + text );
	}
}
}  // namespace cxxopts::values

namespace cxxopts_helper
{

inline std::string toString( const std::chrono::year_month_day& ymd )
{
	std::ostringstream os;
	os << std::format( "%Y-%m-%d", ymd );
	return os.str( );
}

inline std::string toString( const std::chrono::system_clock::time_point& tp )
{
	using namespace std::chrono;
	std::time_t t = system_clock::to_time_t( tp );
	std::tm tm = *std::localtime( &t );
	char buf[ 32 ];
	std::strftime( buf, sizeof( buf ), "%Y-%m-%d %H:%M:%S", &tm );
	return buf;
}

}  // namespace cxxopts_helper

namespace cxxopts_helper
{
namespace detail
{

template< typename T >
struct is_vector : std::false_type
{
};

template< typename T, typename A >
struct is_vector< std::vector< T, A > > : std::true_type
{
};

template< typename T >
inline constexpr bool is_vector_v = is_vector< T >::value;

template< typename T >
struct is_optional : std::false_type
{
};
template< typename T >
struct is_optional< std::optional< T > > : std::true_type
{
};
template< typename T >
inline constexpr bool is_optional_v = is_optional< T >::value;

template< typename T >
struct has_value_type
{
private:
	template< typename U >
	static std::true_type test( typename U::value_type* );  // SFINAE-friendly overload
	template< typename U >
	static std::false_type test( ... );  // Fallback overload

public:
	static constexpr bool value = decltype( test< T >( nullptr ) )::value;
};

struct ArgBinding
{
	std::string fullName;
	std::string longName;
	std::string desc;
	std::shared_ptr< cxxopts::Value > value;
	bool required = false;
	std::function< void( const cxxopts::ParseResult& ) > postParse;
	std::function< void( ) > validateRange;

	template< typename T >
	ArgBinding( std::string name, std::string desc, T& ref )
		: fullName( std::move( name ) ),
		  desc( std::move( desc ) )
	{
		const size_t posLongName = fullName.find( ',' );
		if( posLongName == std::string::npos )
			longName = fullName;
		else
			longName = fullName.substr( posLongName + 1 );

		if constexpr( !detail::has_value_type< std::decay_t< T > >::value )
		{
			init( ref );
		}
		else if constexpr( std::is_same_v< std::decay_t< T >,
										   std::optional< typename T::value_type > > )
		{
			initOptional( ref );
		}
		else
		{
			init( ref );
		}
	}

	template< typename T, typename BoundT >
	ArgBinding( std::string name, std::string desc, T& ref, BoundT minVal, BoundT maxVal )
		: ArgBinding( std::move( name ), std::move( desc ), ref )
	{
		validateRange = [ name = longName, &ref, minVal, maxVal ]( )
		{
			auto checkElem = [ & ]( const auto& v )
			{
				using ElemT = std::decay_t< decltype( v ) >;
				if( v < static_cast< ElemT >( minVal ) || v > static_cast< ElemT >( maxVal ) )
				{
					throw cxxopts::exceptions::parsing(
						"Option --" + name + " value " + std::to_string( v ) + " out of range [" +
						std::to_string( minVal ) + ", " + std::to_string( maxVal ) + "]" );
				}
			};
			if constexpr( is_vector_v< std::decay_t< T > > )
			{
				for( const auto& elem: ref )
					checkElem( elem );
			}
			else if constexpr( is_optional_v< std::decay_t< T > > )
			{
				if( ref.has_value( ) )
					checkElem( *ref );
			}
			else
			{
				checkElem( ref );
			}
		};
	}

	void bind( cxxopts::Options& opts ) const
	{
		opts.add_options( )( fullName, desc, value );
	}

private:
	template< typename T >
	void init( T& ref )
	{
		auto val = cxxopts::value< T >( ref );

		if constexpr( std::is_same_v< T, bool > )
			val->implicit_value( "true" );
		else if constexpr( is_vector_v< std::decay_t< T > > )
		{
			if( !ref.empty( ) )
				val->default_value( toDefaultString( ref ) );
		}
		else if constexpr( std::is_default_constructible_v< T > )
		{
			if( T { } == ref )
				required = true;
			else
				val->default_value( toDefaultString( ref ) );
		}

		value = std::shared_ptr< cxxopts::Value >( std::move( val ) );
	}

	template< typename T >
	void initOptional( T& ref )
	{
		auto val = cxxopts::value< T >( ref );
		postParse = [ this, &ref ]( const cxxopts::ParseResult& result )
		{
			if( result.count( longName ) )
				ref = result[ longName ].as< T >( );
			else
				ref.reset( );
		};
		value = std::shared_ptr< cxxopts::Value >( std::move( val ) );
	}

	template< typename T >
	static std::string toDefaultString( const T& value )
	{
		if constexpr( std::is_same_v< T, bool > )
			return value ? "true" : "false";
		else if constexpr( std::is_arithmetic_v< T > )
			return std::to_string( value );
		else if constexpr( std::is_same_v< T, std::string > )
			return value;
		else if constexpr( std::is_same_v< T, std::filesystem::path > )
			return value.string( );
		else if constexpr( std::is_same_v< T, std::chrono::year_month_day > )
			return toString( value );
		else if constexpr( std::is_same_v< T, std::chrono::system_clock::time_point > )
			return toString( value );
		else if constexpr( std::is_same_v< T, std::chrono::seconds > )
			return std::to_string( value.count( ) );
		else if constexpr( is_vector_v< std::decay_t< T > > )
		{
			std::string result;
			for( size_t i = 0; i < value.size( ); ++i )
			{
				if( i > 0 )
					result += ",";
				result += toDefaultString( value[ i ] );
			}
			return result;
		}
		else
			static_assert( false, "Unsupported type" );
	}
};

}  // namespace detail

class Binder
{
public:
	Binder( cxxopts::Options& optr, std::vector< detail::ArgBinding > bindings )
		: m_opts( optr ),
		  m_bindings( std::move( bindings ) )
	{
		for( const detail::ArgBinding& binding: m_bindings )
			binding.bind( m_opts );
	}

	void setConfigNames( const std::vector< std::string >& names )
	{
		m_configNames = names;
	}

	void pushOrReplaceArg( const std::string& arg )
	{
		std::string key;
		if( arg.size( ) > 2 && arg.starts_with( "--" ) )
		{
			size_t eqPos = arg.find( '=' );
			key = arg.substr( 0, eqPos );
		}
		else if( arg.size( ) > 1 && arg[ 0 ] == '-' && arg[ 1 ] != '-' )
		{
			size_t eqPos = arg.find( '=' );
			key = arg.substr( 0, eqPos );
		}

		if( !key.empty( ) )
		{
			for( auto& existing: m_args )
			{
				if( existing == key || existing.starts_with( key + "=" ) )
				{
					existing = arg;
					return;
				}
			}
		}
		m_args.push_back( arg );
	}

	bool loadOverrides( const std::filesystem::path& file, bool forceYaml = false )
	{
		if( !std::filesystem::exists( file ) )
		{
			std::cerr << "Warning: Config file does not exist: " << file << std::endl;
			return false;
		}

		if( file.extension( ) == ".yaml" || file.extension( ) == ".yml" || forceYaml )
		{
#if __has_include( <fkYAML/node.hpp>)
			std::ifstream is( file.string( ) );
			if( is.is_open( ) )
			{
				fkyaml::node j = fkyaml::node::deserialize( is );
				if( j.is_mapping( ) )
				{
					for( auto& it: j.get_value_ref< const fkyaml::node::mapping_type& >( ) )
					{
						std::string key = it.first.get_value< std::string >( );
						bool found = false;
						for( const auto& b: m_bindings )
						{
							if( b.longName == key )
							{
								found = true;
								break;
							}
						}
						if( !found )
							continue;

						auto& val = it.second;
						if( val.is_boolean( ) )
						{
							if( val.get_value< bool >( ) )
								pushOrReplaceArg( "--" + key );
						}
						else if( val.is_sequence( ) )
						{
							for( auto& item:
								 val.get_value_ref< const fkyaml::node::sequence_type& >( ) )
							{
								pushOrReplaceArg( "--" + key + "=" +
												  item.get_value< std::string >( ) );
							}
						}
						else if( val.is_string( ) )
						{
							pushOrReplaceArg( "--" + key + "=" + val.get_value< std::string >( ) );
						}
						else if( val.is_integer( ) )
						{
							pushOrReplaceArg( "--" + key + "=" +
											  std::to_string( val.get_value< int >( ) ) );
						}
						else if( val.is_float_number( ) )
						{
							pushOrReplaceArg( "--" + key + "=" +
											  std::to_string( val.get_value< double >( ) ) );
						}
					}
					return true;
				}
			}
#else
			std::cerr << "Warning: fkYAML not available to parse " << file << std::endl;
#endif
		}
		else if( file.extension( ) == ".args" )
		{
			std::cerr << "Loading config from " << file << std::endl;
			std::ifstream is( file.string( ) );
			if( is.is_open( ) )
			{
				std::string line;
				while( !is.eof( ) )
				{
					getline( is, line );
					line.erase( 0, line.find_first_not_of( " \t\r\n" ) );
					line.erase( line.find_last_not_of( " \t\r\n" ) + 1 );
					if( !line.empty( ) && line[ 0 ] != '#' )
						pushOrReplaceArg( line );
				}
				return true;
			}
		}
		return false;
	}

	cxxopts::ParseResult parse( int argc, const char** argv )
	{
		m_args.clear( );
		if( argc > 0 )
			m_args.push_back( argv[ 0 ] );

		std::string explicitConfig;
		for( int i = 1; i < argc && explicitConfig.empty( ); ++i )
		{
			std::string arg = argv[ i ];
			for( const auto& confName: m_configNames )
			{
				if( arg.starts_with( confName + "=" ) )
				{
					explicitConfig = arg.substr( confName.length( ) + 1 );
					break;
				}
				else if( arg == confName && i + 1 < argc )
				{
					explicitConfig = argv[ i + 1 ];
					break;
				}
			}
		}

		if( !explicitConfig.empty( ) )
		{
			// if( !loadOverrides( explicitConfig, true ) )
			if( !loadOverrides( explicitConfig ) )
				std::cerr << "Warning: Could not load config file: " << explicitConfig << std::endl;
		}
		else if( argc > 0 && argv[ 0 ] != nullptr )
		{
			std::error_code ec;
			const auto exePath =
				std::filesystem::weakly_canonical( std::filesystem::path( argv[ 0 ] ), ec );
			const auto appDir =
				ec ? std::filesystem::path( argv[ 0 ] ).parent_path( ) : exePath.parent_path( );
			const auto appName =
				( ec ? std::filesystem::path( argv[ 0 ] ) : exePath ).stem( ).string( );
			if( !appName.empty( ) )
			{
				const auto baseDir = appDir.empty( ) ? std::filesystem::current_path( ) : appDir;
				loadOverrides( baseDir / ( appName + ".args" ) );
				loadOverrides( baseDir / ( appName + ".yaml" ) );
				loadOverrides( baseDir / ( appName + ".yml" ) );
			}
		}

		for( int i = 1; i < argc; ++i )
		{
			pushOrReplaceArg( argv[ i ] );
		}

		std::vector< const char* > args_ptrs;
		for( const auto& arg: m_args )
		{
			args_ptrs.push_back( arg.c_str( ) );
		}
		int parse_argc = args_ptrs.size( );
		const char** parse_argv = args_ptrs.data( );

		try
		{
			cxxopts::ParseResult result = m_opts.parse( parse_argc, parse_argv );
			validate( result );

			for( const detail::ArgBinding& binding: m_bindings )
				if( binding.postParse )
					binding.postParse( result );

			return result;
		}
		catch( const cxxopts::exceptions::parsing& e )
		{
			std::cerr << "Error: " << e.what( ) << std::endl << std::endl;
			showArgs( );
			showHelp( );
			std::exit( EXIT_FAILURE );
		}
	}

	void showArgs( ) const
	{
		std::string sep = "";
		for( const auto& arg: m_args )
		{
			std::cerr << sep << arg;
			sep = " ";
		}
		std::cerr << std::endl << std::endl;
	}

	void showHelp( ) const
	{
		std::cerr << m_opts.help( ) << std::endl;
	}

private:
	void validate( const cxxopts::ParseResult& result ) const
	{
		for( const detail::ArgBinding& binding: m_bindings )
		{
			if( binding.required && result.count( binding.longName ) == 0 )
			{
				throw cxxopts::exceptions::parsing( std::string( "Missing required option: --" ) +
													binding.longName );
			}
			if( binding.validateRange )
				binding.validateRange( );
		}
	}

	cxxopts::Options& m_opts;
	std::vector< detail::ArgBinding > m_bindings;
	std::vector< std::string > m_args;
	std::vector< std::string > m_configNames;
};

}  // namespace cxxopts_helper
