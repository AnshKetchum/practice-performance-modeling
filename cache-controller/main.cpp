#include <iostream>
#include "transaction.hpp"
#include "cache.hpp"
#define MAX_TRANSACTION_TICKS 100
using namespace std;
using pib = pair<int32_t, bool>;

bool enqueue_data(address_type addr, bool write, data_type data, DirectMappedCacheController& fq, ReadyValidTransaction<CacheRequest>& input_handshake) {

    CacheRequest request_data;
    request_data.address = addr;
    request_data.write_data = data;
    request_data.request_type = (write ? CacheRequestType::WRITE : CacheRequestType::READ);
    

    for(int i = 0; i < MAX_TRANSACTION_TICKS; i++) {
        input_handshake.producer.data = request_data;
        input_handshake.producer.valid = true;
        fq.tick();
        // std::cout << "Tick: " << i << " " << input_handshake.producer.valid << " " << input_handshake.consumer.ready << " data=" << input_handshake.producer.data << std::endl;
        if(input_handshake.fire()) {
            std::cout << "Transaction Enqueue Fire: " << std::endl;
            return true;
        }
    }

    // Epilogue
    input_handshake.producer.valid = false;
    return false;
}

CacheLine dequeue_data(DirectMappedCacheController& cache, ReadyValidTransaction<CacheLine>& output_handshake) {
    CacheLine ret;

    for(int i = 0; i < MAX_TRANSACTION_TICKS; i++) {
        output_handshake.consumer.ready = true;
        cache.tick();
        if(output_handshake.fire()) {
            std::cout << "Transaction Dequeue Fire: " << output_handshake.data().tag << " " << output_handshake.data().valid << std::endl;
            ret = output_handshake.data();
            break;
        }
    }

    // Epilogue
    output_handshake.consumer.ready = false;
    return ret;
}

void basic_test() {
    // Create a queue of size 10
    ReadyValidTransaction<CacheRequest> input_handshake;
    ReadyValidTransaction<CacheLine> output_handshake;

    DirectMappedCacheController cache(32, 1, 1, &input_handshake, &output_handshake); 

    // Enqueue data
    bool b = enqueue_data(0xDEADBEEF, 1, 10, cache, input_handshake);
    std::cout << " Enqueue should work - " << b << std::endl;

    // Dequeue data
    CacheLine r = dequeue_data(cache, output_handshake);
    std::cout << " Dequeue data " << r.data[0] << std::endl;
}

int main()
{
    // Basic test
    basic_test();


    return 0;
}