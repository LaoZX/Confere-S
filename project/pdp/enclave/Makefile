SGX_SDK ?= /opt/intel/sgxsdk
SGX_ARCH ?= x64

ENCLAVE_NAME := Enclave
ENCLAVE_SO := $(ENCLAVE_NAME).so
ENCLAVE_SIGNED := $(ENCLAVE_NAME).signed.so
ENCLAVE_KEY := Enclave_private.pem

SGX_COMMON_CFLAGS := -Wall -Wextra -O2
SGX_T_CFLAGS := $(SGX_COMMON_CFLAGS) -fPIC -nostdinc -fvisibility=hidden -fpie -fstack-protector
SGX_T_CFLAGS += -I$(SGX_SDK)/include -I$(SGX_SDK)/include/tlibc -I$(SGX_SDK)/include/tlibcxx
SGX_T_CFLAGS += -I$(SGX_SDK)/include/libcxx

SGX_T_LDFLAGS := -Wl,-z,relro,-z,now,-z,noexecstack
SGX_T_LDFLAGS += -Wl,--no-undefined -nostdlib -nodefaultlibs -nostartfiles
SGX_T_LDFLAGS += -L$(SGX_SDK)/lib64 -Wl,--whole-archive -lsgx_trts -Wl,--no-whole-archive
SGX_T_LDFLAGS += -Wl,--start-group -lsgx_tstdc -lsgx_tcxx -lsgx_tcrypto -lsgx_tservice -Wl,--end-group
SGX_T_LDFLAGS += -Wl,-Bstatic -Wl,-Bsymbolic -Wl,--no-undefined
SGX_T_LDFLAGS += -Wl,-pie,-eenclave_entry -Wl,--export-dynamic -Wl,--defsym,__ImageBase=0 -Wl,--gc-sections
SGX_T_LDFLAGS += -Wl,--version-script=Enclave.lds

all: $(ENCLAVE_SIGNED)

Enclave_t.c Enclave_t.h: Enclave.edl
	$(SGX_SDK)/bin/x64/sgx_edger8r --trusted $< --search-path $(SGX_SDK)/include

Enclave_t.o: Enclave_t.c Enclave_t.h
	$(CC) $(SGX_T_CFLAGS) -c $< -o $@

Enclave.o: Enclave.cpp Enclave_t.h
	$(CXX) $(SGX_T_CFLAGS) -fno-exceptions -fno-rtti -c $< -o $@

$(ENCLAVE_SO): Enclave_t.o Enclave.o
	$(CXX) $^ -o $@ $(SGX_T_LDFLAGS)

$(ENCLAVE_KEY):
	openssl genrsa -3 -out $@ 3072

$(ENCLAVE_SIGNED): $(ENCLAVE_SO) Enclave.config.xml $(ENCLAVE_KEY)
	$(SGX_SDK)/bin/x64/sgx_sign sign -key $(ENCLAVE_KEY) \
		-enclave $(ENCLAVE_SO) -out $@ -config Enclave.config.xml

clean:
	rm -f *.o Enclave_t.* $(ENCLAVE_SO) $(ENCLAVE_SIGNED) $(ENCLAVE_KEY)
