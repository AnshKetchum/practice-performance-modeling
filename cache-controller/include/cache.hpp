#include <iostream>
#include <vector>
#include <map>
#include <cmath>
#include <string>
using address_type = u_int32_t;
using data_type = u_int32_t;

/*
Each cache line size will be of 32 uint32s


*/

struct CacheLine {
    address_type tag;   
    std::vector<data_type> data;
    bool valid;
    bool dirty;
};

enum class CacheState {
    IDLE,
    TAG_EXTRACT, 
    TAG_CHECK,
    EVICT_LINE,
    FETCH_LINE, 
    PERFORM_WRITE,
    RESPONSE
};

const char* cache_state_string(CacheState s) {
    if(s == CacheState::IDLE) return "IDLE";
    if(s == CacheState::TAG_EXTRACT) return "TAG_EXTRACT";
    if(s == CacheState::TAG_CHECK) return "TAG_CHECK";
    if(s == CacheState::EVICT_LINE) return "EVICT_LINE";
    if(s == CacheState::FETCH_LINE) return "FETCH_LINE";
    if(s == CacheState::PERFORM_WRITE) return "PERFORM_WRITE";
    if(s == CacheState::RESPONSE) return "RESPONSE";

    return "";
}

enum class CacheRequestType {
    READ,
    WRITE   
};

struct CacheRequest {
    address_type address;
    data_type write_data;
    CacheRequestType request_type;
};

// Track internal cache state
struct InternalCacheState {
    address_type tag;
    address_type index;
    address_type offset;
    CacheRequest request;
};

// Bitmasking utilities
address_type get_mask(int number_of_bits) {
    return (1 << (number_of_bits)) - 1;
}

address_type get_bit_mask(int start_index, int end_index) {
    return get_mask(end_index + 1) - get_mask(start_index);
}

address_type get_masked_bits(address_type address, int start_index, int end_index) {
    if(end_index < start_index) return 0;
    return (get_bit_mask(start_index, end_index) & address) >> start_index;
}

int log2ceil(unsigned int n) {
    if (n <= 1) return 0;
    return static_cast<int>(std::ceil(std::log2(n)));
}

std::map<address_type, CacheLine> memory;

CacheLine make_valid_empty_cache_line(int size_in_bytes) {
    CacheLine cache_line;
    cache_line.dirty = false;
    cache_line.valid = true;

    double num_bytes = ceil(((double)size_in_bytes) / sizeof(address_type));
    cache_line.data.resize(int(num_bytes));

    return cache_line;
}

class DirectMappedCacheController {

    public: 
        int size_in_mib;
        int block_size_in_bytes;
        int address_bits;

        // Direct Map configuration bits
        int num_indices;
        int num_offsets;
        int num_tags;

        // State registers
        CacheState state;
        CacheState next_state; 

        std::vector<CacheLine> lines;

        // Request interface - Here we are consumers
        ReadyValidTransaction<CacheRequest>* input_handshake;

        // Response interface - Here we are producers
        ReadyValidTransaction<CacheLine>* output_handshake;

        // Registers to track current state
        InternalCacheState current_state;

        // No default constructor
        DirectMappedCacheController(int address_bits, int size_in_mib, int block_size_in_bytes, ReadyValidTransaction<CacheRequest>* input_handshake, ReadyValidTransaction<CacheLine>* output_handshake): address_bits(address_bits), size_in_mib(size_in_mib), block_size_in_bytes(block_size_in_bytes), input_handshake(input_handshake), output_handshake(output_handshake), state(CacheState::IDLE), next_state(CacheState::IDLE) {
            // We will assume size_in_mib is divisible by block_size
            this->num_indices = log2ceil((size_in_mib * (1 << 20)) / block_size_in_bytes);
            this->num_offsets = log2ceil(block_size_in_bytes);
            this->num_tags = address_bits - (num_indices + num_offsets);

            // Resize the lines to the total number of indices
            for(int i = 0; i < (1 << num_indices); i++) {
                lines.push_back(make_valid_empty_cache_line(block_size_in_bytes));
            }

            std::cout << "Line size - " << lines[0].data.size() << std::endl;
        }

        void tick() {
            // Set combinational signals
            input_handshake->consumer.ready = (state == CacheState::IDLE);
            output_handshake->producer.valid = (state == CacheState::RESPONSE);

            std::cout << "Setting data for line - " << current_state.index << std::endl;
            output_handshake->producer.data = lines[current_state.index];

            address_type masked_address = current_state.request.address & get_mask(num_offsets);

            // FSM 
            switch(state) {
                case CacheState::IDLE:
                    {
                        std::cout << "[Cache State]: IDLE" << std::endl; 
                        if(input_handshake->fire()) {
                            next_state = CacheState::TAG_EXTRACT;
                            current_state.request = input_handshake->data();
                        }
                        printf("[Cache State] - Request Handshake - Fire %d\n", output_handshake->fire());
                        break;
                    }
                case CacheState::TAG_EXTRACT:
                    {
                        std::cout << "[Cache State]: TAG_EXTRACT" << std::endl; 

                        // Extract tag, index, and offsets combinationally
                        current_state.offset = get_masked_bits(current_state.request.address, 0, num_offsets - 1);
                        current_state.index  = get_masked_bits(current_state.request.address, num_offsets, num_offsets + num_indices - 1);
                        current_state.tag    = get_masked_bits(current_state.request.address, num_offsets + num_indices, address_bits - 1);

                        next_state = CacheState::TAG_CHECK;
                        printf("[Cache State] - TAG_EXTRACT - Tag=%x (range %d - %d) Index=%x (range %d - %d, total = %d) Offset=%x (range %d - %d) Next State = %s\n", current_state.tag, num_offsets + num_indices, address_bits - 1, current_state.index, num_offsets, num_offsets + num_indices - 1, (1 << num_indices), current_state.offset, 0, num_offsets - 1, cache_state_string(next_state));
                        break;
                    }
                
                case CacheState::TAG_CHECK:
                    {
                        std::cout << "[Cache State]: TAG_CHECK" << std::endl; 

                        // Check if the line at the index is valid
                        // (1) Valid Data, (2) No dirt, and (3) Tag matches
                        // These three criteria define a "cache hit"
                        bool valid_line = lines[current_state.index].valid;
                        bool dirty = lines[current_state.index].dirty;
                        bool matches_tag = (lines[current_state.index].tag == current_state.tag);

                        if(valid_line && !dirty && matches_tag) {
                            next_state = CacheState::PERFORM_WRITE;
                        } 
                        else if(!valid_line && dirty && matches_tag) {
                            next_state = CacheState::EVICT_LINE; // Write the line back to memory
                        }
                        else {
                            next_state = CacheState::FETCH_LINE; // Just fetch the line
                        }
                        printf("[Cache State] - TAG_CHECK - Valid=%d Dirty=%d Tag Match=%d\n Next State = %s\n", valid_line, dirty, matches_tag, cache_state_string(next_state));
                        break;
                    }
                
                case CacheState::EVICT_LINE: 
                    {
                        // Write the line back to memory                    
                        std::cout << "[Cache State]: EVICT_LINE " << std::endl; 
                        memory[masked_address] = lines[current_state.index];

                        // Easy - just set valid to false
                        lines[current_state.index].valid = false;
                        next_state = CacheState::FETCH_LINE;
                        printf("[Cache State] - EVICT_LINE - Wrote to address %x Next State = %s\n", masked_address, cache_state_string(next_state));
                        break;
                    }

                case CacheState::FETCH_LINE: // TODO: for now, this is a one cycle cache
                    {
                        // Retrieve data from memory, or create a new line on the fly
                        std::cout << "[Cache State]: FETCH_LINE" << std::endl; 

                        // Load data from our backing memory
                        if(memory.find(masked_address) == memory.end()) {
                            memory[masked_address] = make_valid_empty_cache_line(block_size_in_bytes);
                        }

                        // Retrieve the line into our cache
                        lines[current_state.index] = memory[masked_address];
                        next_state = CacheState::PERFORM_WRITE;
                        printf("[Cache State] - FETCH LINE - Retrieved address %x Next State = %s\n", masked_address, cache_state_string(next_state));
                        break;
                    }
                
                case CacheState::PERFORM_WRITE:
                    {
                        // Retrieve data from memory, or create a new line on the fly
                        std::cout << "[Cache State]: PERFORM_WRITE" << std::endl; 
                        next_state = CacheState::RESPONSE;
                        printf("[Cache State] - PERFORM_WRITE - Wrote data %d to index %d, offset %d Next state = %s\n", current_state.request.write_data, current_state.index, current_state.offset, cache_state_string(next_state));

                        // Only perform a write if the request has type write
                        if(current_state.request.request_type == CacheRequestType::WRITE) {
                            std::cout << "Lines - " << lines[current_state.index].data.size() << std::endl;
                            lines[current_state.index].data[current_state.offset] = current_state.request.write_data;
                            lines[current_state.index].dirty = true;
                        }

                        break;
                    }
                
                case CacheState::RESPONSE:
                    {
                        if(output_handshake->fire()) {
                            next_state = CacheState::IDLE;
                        }
                        printf("[Cache State] - Response Handshake - Fire %d Next state = %s\n", output_handshake->fire(), cache_state_string(next_state));
                        break;
                    }

                default: 
                    break;

            }
            state = next_state;
        }

};