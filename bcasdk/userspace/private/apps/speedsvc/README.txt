
The Broadcom Speed Service application is available in all BCA platforms.
(The speedservice feature must be enabled in menuconfig).
The client code runs on the gateway and the server side runs on the network.
This code can be compiled as a standalone server application for standard Linux PCs (Desktop).


In order to build Speed Service to run on a Linux PC, do the following:

gcc -Wall -D_REENTRANT -D_POSIX_TIMERS speedsvc.c -o speedsvc -lrt

To run with default TCP and UDP ports:

./speedsvc server

To run with custom TCP and UDP ports:

./speedsvc server <tcp_port> <udp_port>


