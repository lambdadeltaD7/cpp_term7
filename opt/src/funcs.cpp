#include "funcs.h"


Func f1(
	2,
	[](const vec& x){
		return x[0] * x[0] + x[1] * x[1];
	},
	[](const Rect& r){
		return vec{0.0, 0.0};
	},
	"f1(x) = x0^2 + x1^2"
	
);


Func f2(
	2,
	[](const vec& x){
		return 100.0 * std::pow(x[1] - x[0] * x[0], 2)
			 + std::pow(1.0 - x[0], 2);
	},
	[](const Rect& r){
		return vec{0.0, 0.0};
	},
	"f2(x) = 100*(x1 - x0^2)^2 + (1 - x0)^2"
	
);


Func f3(
	3,
	[](const vec& x){
		return x[0] * x[0] + x[1] * x[1] - x[2] * x[2];
	},
	[](const Rect& r){
		return vec{0.0, 0.0, 0.0};
	},
	"f3(x) = x0^2 + x1^2 - x2^2"
	
);


Func f4(
	3,
	[](const vec& x){
		return std::pow(x[0] - 1.0, 2)
			 + std::pow(x[1] + 2.0, 2)
			 + std::pow(x[2] - 0.5, 2);
	},
	[](const Rect& r){
		return vec{0.0, 0.0, 0.0};
	},
	"f4(x) = (x0 - 1)^2 + (x1 + 2)^2 + (x2 - 0.5)^2"
	
);


std::vector<Func> funcs{f1, f2, f3, f4};

