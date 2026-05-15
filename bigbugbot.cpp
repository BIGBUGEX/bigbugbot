#include <cstdio>
#include <cstdlib>
#include <cctype>
#include <curl/curl.h>
#include <string>
#include <string_view>
#include <vector>
#include <map>

#include <iostream>

struct html_c {
	struct element_c {
		std::string_view tag;
		
		struct attrib_c { std::string_view name, value; };
		
		std::vector<attrib_c> attributes;
		std::string_view innerHtml,outerHtml;
		
		unsigned container, end;
	};
	
	static struct tag_test_c {
		std::map<std::string_view,bool> test;
		
		tag_test_c() {
			test["input"] = true;
			test["meta"] = true;
			test["link"] = true;
			test["path"] = true;
			test["circle"] = true;
			test["line"] = true;
			test["br"] = true;
			test["img"] = true;
			test["DOCTYPE"] = true;
		}
		
		bool operator[]( const std::string_view &tag ) {
			return test.find( tag ) != test.end();
		}
	} is_single_tag;
	
	std::vector<element_c> elements;
	
	static void after( const std::string &data, unsigned &p, const std::string_view &what ) {
		for( ; p < data.size(); p++ )
		if( data[p] == what[0] ) {
			unsigned i = what.size() - 1;
			
			p += i;
			
			if( p >= data.size() ) break;
			
			while( i && data[p] == what[i] ) p--, i--;
			
			if( !i ) {
				p += what.size();
				break;
			}else {
				p -= i;
			}
		}
	}
	
	void parse( const std::string &data, unsigned cont, unsigned &p ) {
		unsigned outerHtmlB, outerHtmlE, innerHtmlB, innerHtmlE,
			tagB, tagE, atnb, atne, atvb, atve, index;
		
		while( p < data.size() && data[p] != '<' ) p++;
		
		outerHtmlB = p++;
		tagB = p;
		
		if( p >= data.size() || data[p] == '/' ) return;
		
		while( p < data.size() && isalpha( data[p] ) ) p++;
		
		if( p >= data.size() ) return;
		
		if( p == tagB && data[p] == '!' )
		if( p < data.size() - 3 && data[p + 1] == '-' && data[p + 2] == '-' ) {
			p += 3;
			tagE = p;
			innerHtmlB = p;
			
			do { p++;
				while( p < data.size() && data[p] != '>' ) p++;
			} while( p < data.size() && ( data[p - 2] != '-' || data[p - 1] != '-' ) );
			
			innerHtmlE = p - 2;
			
			element_c com;
			
			com.tag = std::string_view( &data[tagB], tagE - tagB );
			com.innerHtml = std::string_view( &data[innerHtmlB], innerHtmlE - innerHtmlB );
			com.outerHtml = std::string_view( &data[outerHtmlB], ++p - outerHtmlB );
			com.container = cont;
			com.end = elements.size();
			elements.push_back( com );
			
			return;
		} else {
			tagB = ++p;
			
			while( p < data.size() && isalpha( data[p] ) ) p++;
		}
		
		element_c e;
		
		e.tag = std::string_view( &data[tagB], ( tagE = p ) - tagB );
		e.container = cont;
		
		while( p < data.size() && data[p] != '>' ) p++;
		
		if( p >= data.size() ) return;
		
		atnb = tagE;
		
		do {
			for( ; atnb < p && !isalpha( data[atnb] ); atnb++ );
			
			for( atne = atnb; atne < p && isalpha( data[atne] ); atne++ );
			
			for( atvb = atne; atvb < p && !( data[atvb] == '\"' || data[atvb] == '\'' ); atvb++ );
			
			if( atvb >= p ) break;
			
			char txt = data[atvb];
			
			for( atve = ++atvb; atve < p && data[atve] != txt; atve++ );
			
			if( atve < p ) {
				element_c::attrib_c a;
				
				a.name = std::string_view( &data[atnb], atne - atnb );
				a.value = std::string_view( &data[atvb], atve - atvb );
				e.attributes.push_back( a );
			}
			
			atnb = atve + 1;
		} while( atnb < p );
		
		innerHtmlB = ++p;
		
		if( is_single_tag[e.tag] ) {
			e.innerHtml = std::string_view( &data[p], 0 );
			e.outerHtml = std::string_view( &data[outerHtmlB], p - outerHtmlB );
			e.end = elements.size() + 1;
			elements.push_back( e );
			
			return;
		}
		
		if( e.tag == "script" ) {
			after( data, p, "</script>" );
			e.innerHtml = std::string_view( &data[innerHtmlB], p - 9 - innerHtmlB );
			e.outerHtml = std::string_view( &data[outerHtmlB], p - outerHtmlB );
			e.end = elements.size() + 1;
			elements.push_back( e );
			
			return;
		}else if( e.tag == "style" ) {
			after( data, p, "</style>" );
			e.innerHtml = std::string_view( &data[innerHtmlB], p - 8 - innerHtmlB );
			e.outerHtml = std::string_view( &data[outerHtmlB], p - outerHtmlB );
			e.end = elements.size() + 1;
			elements.push_back( e );
			
			return;
		}
		
		index = elements.size();
		elements.push_back( e );
		
		do {
			parse( data, index, p );
		} while( p < data.size() && data[p] != '/' );
		
		elements[index].innerHtml = std::string_view( &data[innerHtmlB], p - 1 - innerHtmlB );
		elements[index].end = elements.size();
		
		for( tagB = ++p; p < data.size() && isalpha( data[p] ); p++ );
		
		elements[index].outerHtml = std::string_view( &data[outerHtmlB], ++p - outerHtmlB );
	}
	
	void parseHtml( const std::string &data ) {
		element_c e;
		unsigned p = 0;
		
		e.container = 0;
		e.tag = std::string_view( "document" );
		e.innerHtml = e.outerHtml = std::string_view( data );
		elements.push_back( e );
		
		do {
			parse( data, 0, p );
		} while( p < data.size() );
		
		elements[0].end = elements.size();
	}
	
	void debug_out() {
		for( unsigned i = 0; i < elements.size(); i++ ) {
			for( unsigned j = i; j; j = elements[j].container ) std::cout << ' ';
			
			std::cout << elements[i].tag << "{ ";
			
			for( unsigned j = 0; j < elements[i].attributes.size(); j++ ) {
				std::cout << elements[i].attributes[j].name << "=\"" << elements[i].attributes[j].value << "\" ";
			}
			
			std::cout << "}[" << elements[i].end - i << "]\n";
		}
	}
};

html_c::tag_test_c html_c::is_single_tag;

struct site_c {
	std::string url, rawcontent;
	unsigned httpcode;
	CURL *curl;
	
	site_c() {
		url = "";
		curl = curl_easy_init();
		curl_easy_setopt( curl, CURLOPT_VERBOSE, 1L );
		curl_easy_setopt( curl, CURLOPT_COOKIEFILE, "" );
	}
	
	CURLcode doreq() {
		CURLcode res;
		char *_loc;
		
		curl_easy_setopt( curl, CURLOPT_WRITEFUNCTION,
			( size_t (*)(void*,size_t,size_t,void*) ) cbw
		);
		curl_easy_setopt( curl, CURLOPT_WRITEDATA, this );
		rawcontent = "";
		curl_easy_setopt( curl, CURLOPT_USERAGENT, "bigbugbot/1.0" );
		res = curl_easy_perform( curl );
		
		if( res != CURLE_OK ) return res;
		
		res = curl_easy_getinfo( curl, CURLINFO_RESPONSE_CODE, &httpcode );
		
		if( res != CURLE_OK ) return res;
		
		if( httpcode / 100 == 3 ) {
			res = curl_easy_getinfo( curl, CURLINFO_REDIRECT_URL, &_loc );
			
			if( res != CURLE_OK ) return res;
			
			rawcontent = _loc;
			//std::cout << "Redirect to \"" << rawcontent << "\"\n";
		}
		
		return res;
	}
	
	CURLcode get( const std::string_view _url ) {
		url = _url;
		curl_easy_setopt( curl, CURLOPT_URL, url.c_str() );
		curl_easy_setopt( curl, CURLOPT_HTTPGET, 1L );
		
		return doreq();
	}
	
	CURLcode post( const std::string_view _url, const char *_valuelist ) {
		url = _url;
		curl_easy_setopt( curl, CURLOPT_URL, url.c_str() );
		curl_easy_setopt( curl, CURLOPT_POSTFIELDS, _valuelist );
		
		return doreq();
	}

	~site_c() {
		curl_easy_cleanup( curl );
	}
	
	static size_t cbw( void *contents, size_t size, size_t nmemb, site_c *_this ) {
		size_t realsize = size * nmemb;
		std::string part( (char*)contents, realsize );
		
		_this -> rawcontent += part;
		
		return realsize;
	}
};

struct freebgdev_c: site_c {
	CURLcode login( const std::string &user, const std::string &password ) {
		CURLcode res = get( "https://bgdev-free.asm32.info/!login" );
		
		if( res != CURLE_OK ) return res;
		
		html_c html;
		std::string_view ticket;
		bool find = false;
		
		html.parseHtml( rawcontent );
		
		for( unsigned in = 0; !find && in < html.elements.size(); in++ )
		if( html.elements[in].tag == "input" )
		for( unsigned an = 0; !find && an < html.elements[in].attributes.size(); an++ )
		if( html.elements[in].attributes[an].name == "name" )
		if( html.elements[in].attributes[an].value == "ticket" ) {
		for( unsigned av = 0; !find && av < html.elements[in].attributes.size(); av++ )
		if( html.elements[in].attributes[av].name == "value" ) {
			ticket = html.elements[in].attributes[av].value;
			find = true;
		} } else { break; }
		
		if( 1 && find ) {
			res = post( "https://bgdev-free.asm32.info/!login",
				( "username=" + user +
				"&password=" + password +
				"&backlink=/&persistent=1&ticket=" + std::string( ticket ) +
				"&submit.x=0&submit.y=0" ).c_str()
			); 
		}else {
			html.debug_out();
		}
		
		return res;
	}
};

int main() {
	curl_global_init( CURL_GLOBAL_DEFAULT );{
	
	freebgdev_c bgdev;
	CURLcode res;
	
	res = bgdev.login( "bigbugbot", "password" );
	
	if( res == CURLE_OK ) {
		//printf( "%s\n", bgdev.rawcontent.c_str() );
	}else {
		printf( "error:\"%s\"\n", curl_easy_strerror( res ) );
	}
	
	}curl_global_cleanup();
	
	return 0;
}

