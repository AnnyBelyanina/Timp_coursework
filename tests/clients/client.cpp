//C++
#include <iostream>
#include <iomanip>
#include <string>
#include <cstring>
#include <map>
#include <set>
#include <array>
#include <typeinfo>
#include <stdexcept>
#include <system_error>

//UNIX & POSIX
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>

//Crypto++
#include <cryptopp/cryptlib.h>
#include <cryptopp/hex.h>
#include <cryptopp/files.h>
#include <cryptopp/osrng.h>
#define CRYPTOPP_ENABLE_NAMESPACE_WEAK 1
#include <cryptopp/md5.h>

// Defined by makefile. Uncomment if compile without makefile or with own custom makefile
//#define CODE 32

#ifndef CODE
#error CODE not defined. Define CODE in makefile or uncomment in code
#endif

// Define data type
#if CODE==64
typedef uint64_t T;
#elif CODE==32
typedef uint32_t T;
#elif CODE==16
typedef uint16_t T;
#elif CODE==-64
typedef int64_t T;
#elif CODE==-32
typedef int32_t T;
#elif CODE==-16
typedef int16_t T;
#elif CODE==-4
typedef float T;
#elif CODE==-8
typedef double T;
#else
#error Type T not supported
#endif

// Define credentials
#ifndef PASSWORD
#define PASSWORD "P@ssW0rd"
#endif
#ifndef LOGIN
#define LOGIN "user"
#endif

const std::map<char, std::string_view> dict {
    {'f', "float"},
    {'d', "double"},
    {'s', "int16_t"},
    {'t', "uint16_t"},
    {'i', "int32_t"},
    {'j', "uint32_t"},
    {'l', "int64_t"},
    {'m', "uint64_t"},
};

// Allowed names for hash functions
const std::set<std::string_view> hash_names {"MD5", "SHA1", "SHA224", "SHA256"};

// global vectors data
constexpr uint32_t nvect = 4;
constexpr uint32_t vlen = 4;
T  v[nvect][vlen]  {
    1, 2, 3, 4,
#if CODE == 16 or CODE == -16
    800, 1000, 1200, 1200,
    800, 1000, 1200, 1300,
#elif CODE == 32 or CODE == -32
    8000, 10000, 12000, 12000,
    8000, 10000, 12000, 13000,
#else
    80000, 100000, 120000, 120000,
    80000, 100000, 120000, 130000,
#endif
#if CODE > 0
    4000, 5000, 6000, 7000
#elif CODE < -8
    -4000, -5000, -6000, -7000
#else
    -4.4, -5.5, -6.6, -7.7
#endif
};
namespace CPP = CryptoPP;

// connect function
// return open socket
// functions throw system_error if error in send/receive operation
int connect_to_server();

// auth functions
// s - open socket, hash - hash object
// functions throw runtime_error if auth error
//       and throw system_error if error in send/receive operation
void auth_with_salt_by_server(int s, CPP::HashTransformation &hash);
void auth_with_salt_by_client(int s, CPP::HashTransformation &hash);

// calc function
// s - open socket
// functions throw runtime_error if type of server's return value error
//       and throw system_error if error in send/receive operation
void calc_by_server(int s);

int main(int argc, char** argv)
{
    // parse command line
    if (argc == 1) {
        std::cerr << "Usage: client -h for help\n";
        exit(1);
    }
    int opt;
    std::string hash_name;
    bool salt_by_server = false;
    while ((opt = getopt(argc, argv, "-H:S:h")) != -1) {
        switch (opt) {
        case 'S':
            salt_by_server = (optarg[0] == 's');
            break;
        case 'H':
            hash_name = optarg;
            if (hash_names.count(hash_name) == 1) {
                std::clog << "Select hash " << hash_name << std::endl;
                break;
            }
        case 'h':
        default:
            std::cerr << "Usage: client -H MD5|SHA1|SHA224|SHA256 -S s[erver]|c[lient]\n";
            exit(1);
        }
    }
    // oputput vector data
    std::clog<<"Тип данных: "<<dict.at(typeid(T).name()[0])<<std::endl;
    std::clog<<"Векторы (4х4)\n";
    for (int i=0; i<4; ++i) {
        for(int j=0; j<4; ++j) {
            std::clog<<std::setw(10)<<v[i][j];
        }
        std::clog<<std::endl;
    }

    CPP::HashTransformation* hash_ptr;
    if (hash_name == "MD5")
        hash_ptr = new CPP::Weak::MD5;
    else if (hash_name == "SHA1")
        hash_ptr = new CPP::SHA1;
    else if (hash_name == "SHA224")
        hash_ptr = new CPP::SHA224;
    else if (hash_name == "SHA256")
        hash_ptr = new CPP::SHA256;
    else
        std::terminate();

    int s = -1; // working socket
    try {
//----------------------- connect -----------------------
        s = connect_to_server();
//----------------------- auth --------------------------
        if (salt_by_server)
            auth_with_salt_by_server(s, *hash_ptr);
        else
            auth_with_salt_by_client(s, *hash_ptr);
//----------------------- calc --------------------------
        calc_by_server(s);
        close(s);
        delete hash_ptr;
//-------------------------------------------------------
    } catch (std::runtime_error &err) {
        std::clog << err.what() << " Останов.\n";
        close(s);
        exit(1);
    }
}


int connect_to_server()
{
    std::unique_ptr <sockaddr_in> self_addr(new sockaddr_in);
    std::unique_ptr <sockaddr_in> serv_addr(new sockaddr_in);
    self_addr->sin_family = AF_INET;
    self_addr->sin_port = 0;
    self_addr->sin_addr.s_addr = 0;
    serv_addr->sin_family = AF_INET;
    serv_addr->sin_port = htons(33333);
    serv_addr->sin_addr.s_addr = inet_addr("127.0.0.1");
    int s = socket(AF_INET, SOCK_STREAM, 0);
    if ( s == -1 )
        throw std::system_error(errno, std::generic_category());
    std::clog<<"socket success\n";
    int rc = bind(s, (sockaddr*) self_addr.get(), sizeof(sockaddr_in));
    if ( rc == -1 )
        throw std::system_error(errno, std::generic_category());
    std::clog<<"bind success\n";
    rc = connect(s, (sockaddr*) serv_addr.get(), sizeof(sockaddr_in));
    if ( rc == -1 )
        throw std::system_error(errno, std::generic_category());
    std::clog<<"connect success\n";
    return s;
}

void auth_with_salt_by_server(int s, CPP::HashTransformation &hash)
{
    int rc;
    char buff[1024];
    std::clog<<"Фаза аутентификации:\n";
    // send user name
    rc = send(s, LOGIN, strlen(LOGIN), 0);
    if ( rc == -1 )
        throw std::system_error(errno, std::generic_category());
    std::clog<<"send username \"" LOGIN "\"\n";
    // receive SALT/ERR
    rc = recv(s, buff, sizeof buff, 0);
    if ( rc == -1 )
        throw std::system_error(errno, std::generic_category());
    buff[rc] = 0;
    std::string salt(buff, rc);
    std::clog << "receive " << rc << " bytes as SALT: " << salt <<std::endl;
    if (rc != 16) {
        throw std::runtime_error("Это не соль.");;
    }
    // send auth message == hash(salt||password)
    std::string hash_16;
    CPP::StringSource(salt + std::string(PASSWORD), true,
                      new CPP::HashFilter(hash,
                                          new CPP::HexEncoder(
                                                  new CPP::StringSink(hash_16))));
    rc = send(s, hash_16.c_str(), hash_16.length(), 0);
    if ( rc == -1 )
        throw std::system_error(errno, std::generic_category());
    std::clog << "send hash: "<< hash_16 <<std::endl;
    // receive auth ansver OK/ERR
    rc = recv(s, buff, 1024, 0);
    if ( rc == -1 )
        throw std::system_error(errno, std::generic_category());
    buff[rc] = 0;
    std::clog << "receive " << rc << " bytes as answer: " << buff << std::endl;
    if (buff[0] != 'O' && buff[1] != 'K') {
        throw std::runtime_error("Не \"OK\" после аутентификации.");
    }
}

void auth_with_salt_by_client(int s, CPP::HashTransformation &hash)
{
    int rc;
    char buff[1024];
    std::clog<<"Фаза аутентификации:\n";
    // make salt
    CPP::byte salt[8];
    CPP::AutoSeededRandomPool prng;
    prng.GenerateBlock(salt, 8);
    std::string salt_16;
    CPP::ArraySource(salt, 8, true,
                     new CPP::HexEncoder(
                         new CPP::StringSink(salt_16)));
    std::clog << "generate salt: "<< salt_16 <<std::endl;
    // make hash(salt||password)
    std::string hash_16;
    CPP::StringSource(salt_16 + std::string(PASSWORD), true,
                      new CPP::HashFilter(hash,
                                          new CPP::HexEncoder(
                                                  new CPP::StringSink(hash_16))));
    // send auth message
    std::string message(LOGIN);
    message += salt_16 + hash_16;
    rc = send(s, message.c_str(), message.length(), 0);
    if ( rc == -1 )
        throw std::system_error(errno, std::generic_category());
    std::clog << "send message: "<< message <<std::endl;
    // receive OK/ERR
    rc = recv(s, buff, 1024, 0);
    if ( rc == -1 )
        throw std::system_error(errno, std::generic_category());
    buff[rc] = 0;
    std::clog << "receive " << rc << " bytes as answer: " << buff << std::endl;
    if (buff[0] != 'O' && buff[1] != 'K') {
        throw std::runtime_error("Не \"OK\" после аутентификации.");
    }
}

void calc_by_server(int s)
{
    T res;
    int rc;
    std::clog << "Фаза вычислений\n";
    rc = send(s, &nvect, sizeof nvect, 0);
    if ( rc == -1 )
        throw std::system_error(errno, std::generic_category());
    std::clog<<"send numbers of vectors\n";
    for (uint32_t i = 0; i < nvect; ++i) {
        rc = send(s, &vlen, sizeof vlen, 0);
        if ( rc == -1 )
            throw std::system_error(errno, std::generic_category());
        std::clog<<"send size of vector "<<i+1<<std::endl;
        rc = send(s, v[i], sizeof(T) * vlen,0);
        if ( rc == -1 )
            throw std::system_error(errno, std::generic_category());
        std::clog<<"send data of vector "<<i+1<<std::endl;
        rc = recv(s, &res, sizeof(T), 0);
        if ( rc == -1 )
            throw std::system_error(errno, std::generic_category());
        std::clog <<"receive "<<rc<<" bytes as result of calc vector " << i+1 <<": "<<res << std::endl;
        if (rc != sizeof(T))
            throw std::runtime_error("Количество присланных байт не совпадает с размером типа " +
                                     std::string(dict.at(typeid(T).name()[0])));
    }
}
