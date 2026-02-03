loadbal:
	g++ main.cpp -o loadBalancer -lboost_system -lpthread
	./loadBalancer