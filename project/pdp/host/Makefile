SGX_SDK ?= /opt/intel/sgxsdk
SGX_ARCH ?= x64

HOST_BIN := pdp_host
HOST_SRC := host.cpp Enclave_u.c

SGX_COMMON_CFLAGS := -Wall -Wextra -O2
SGX_U_CFLAGS := $(SGX_COMMON_CFLAGS) -I$(SGX_SDK)/include
SGX_U_CFLAGS += -I../enclave -I./third_party

SGX_U_LDFLAGS := -L$(SGX_SDK)/lib64 -lsgx_urts -lsgx_uae_service -lsodium -pthread

all: $(HOST_BIN)

Enclave_u.c Enclave_u.h: ../enclave/Enclave.edl
	$(SGX_SDK)/bin/x64/sgx_edger8r --untrusted $< --search-path $(SGX_SDK)/include --search-path ../enclave

Enclave_u.o: Enclave_u.c Enclave_u.h
	$(CC) $(SGX_U_CFLAGS) -c $< -o $@

host.o: host.cpp Enclave_u.h
	$(CXX) $(SGX_U_CFLAGS) -std=c++11 -c $< -o $@

$(HOST_BIN): host.o Enclave_u.o
	$(CXX) $^ -o $@ $(SGX_U_LDFLAGS)

clean:
	rm -f *.o Enclave_u.* $(HOST_BIN)
