#include <iostream>
namespace{
struct hello{
	hello(){
		std::cout << "hello\n";
	}
	~hello(){
		std::cout << "goodbye\n";
	}
}h;
}
