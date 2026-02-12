#ifndef SRAM_AT_H
#define SRAM_AT_H

#include <systemc>
#include <tlm>
#include <tlm_utils/simple_target_socket.h>
#include <map>
#include <string>
#include <sstream>
#include <iomanip>

using namespace sc_core;
using namespace tlm;
using namespace std;

template <unsigned int ADDR_W = 32, unsigned int DATA_W = 32>
class SramAt : public sc_module {
public:
    tlm_utils::simple_target_socket<SramAt, DATA_W> socket;


sc_signal<uint32_t> addr;
sc_signal<uint32_t> data;
sc_signal<uint32_t> rd_data;
    // [FIX] Moved to public so sc_main can trace it
    sc_signal<bool> activity_signal;

    SC_HAS_PROCESS(SramAt);

    SramAt(sc_module_name name) : sc_module(name), socket("socket") {
        socket.register_nb_transport_fw(this, &SramAt::nb_transport_fw);
        socket.register_b_transport(this, &SramAt::b_transport);
        activity_signal.write(false);
    }

    // --- Core Memory Logic ---
 void execute_transaction(tlm_generic_payload& trans) {
    activity_signal.write(!activity_signal.read());

    uint64_t adr = trans.get_address();
    addr.write((uint32_t)adr);   // write address to signal
    unsigned char* ptr = trans.get_data_ptr();
    uint32_t wdata = 0;
    if (trans.get_data_length() >= 4) {
        memcpy(&wdata, ptr, 4);  // extract 32-bit data
    }
    data.write(wdata);     
    unsigned int len = trans.get_data_length();
    tlm_command cmd = trans.get_command();

    // Safety check for Address Width
    if (ADDR_W < 64 && adr >= (1ULL << ADDR_W)) {
        SC_REPORT_ERROR("SramAt", "Address out of range for defined ADDR_W");
        trans.set_response_status(TLM_ADDRESS_ERROR_RESPONSE);
        return;
    }

    if (cmd == TLM_READ_COMMAND) {
        for (unsigned int i = 0; i < len; i++) {
            ptr[i] = (m_mem.count(adr + i)) ? m_mem[adr + i] : 0x00;
        }

        // --- Added Read Logging ---
        uint32_t rdata = 0;
        if (len >= 4) {
            memcpy(&rdata, ptr, 4);
        }
        rd_data.write(rdata);

        std::stringstream ss;
        ss << "Read " << len << " bytes from Addr 0x" << std::hex << adr 
           << " Data: 0x" << std::setfill('0') << std::setw(8) << rdata;
        SC_REPORT_INFO("SramAt", ss.str().c_str());
        // --------------------------

    } else if (cmd == TLM_WRITE_COMMAND) {
        for (unsigned int i = 0; i < len; i++) {
            m_mem[adr + i] = ptr[i];
        }

        uint32_t wdata = 0;
        if (len >= 4) {
            memcpy(&wdata, ptr, 4);
        }
        data.write(wdata);

        std::stringstream ss;
        ss << "Write " << len << " bytes to Addr 0x" << std::hex << adr 
           << " Data: 0x" << std::setfill('0') << std::setw(8) << wdata;
        SC_REPORT_INFO("SramAt", ss.str().c_str());

    } else {
        SC_REPORT_WARNING("SramAt", "Received TLM_IGNORE_COMMAND or unsupported command");
    }

    trans.set_response_status(TLM_OK_RESPONSE);
}

/*    void execute_transaction(tlm_generic_payload& trans) {

        activity_signal.write(!activity_signal.read());

        uint64_t adr = trans.get_address();
        unsigned char* ptr = trans.get_data_ptr();
        unsigned int len = trans.get_data_length();
        tlm_command cmd = trans.get_command();

uint32_t wdata = 0;
memcpy(&wdata, ptr, 4);
data.write(wdata);


        // Safety check for Address Width
        if (ADDR_W < 64 && adr >= (1ULL << ADDR_W)) {
            SC_REPORT_ERROR("SramAt", "Address out of range for defined ADDR_W");
            trans.set_response_status(TLM_ADDRESS_ERROR_RESPONSE);
            return;
        }

        if (cmd == TLM_READ_COMMAND) {
            for (unsigned int i = 0; i < len; i++) {
                ptr[i] = (m_mem.count(adr + i)) ? m_mem[adr + i] : 0x00;

uint32_t rdata = 0;
memcpy(&rdata, ptr, 4);
rd_data.write(rdata);
            }
            
            // Log reading (Optional: Comment out to reduce noise)
            // std::stringstream ss;
            // ss << "Read " << len << " bytes from Addr 0x" << std::hex << adr;
            // SC_REPORT_INFO("SramAt", ss.str().c_str());

        } else if (cmd == TLM_WRITE_COMMAND) {
            for (unsigned int i = 0; i < len; i++) {
                m_mem[adr + i] = ptr[i];
            }

            std::stringstream ss;
            ss << "Write " << len << " bytes to Addr 0x" << std::hex << adr;
            SC_REPORT_INFO("SramAt", ss.str().c_str());

        } else {
            SC_REPORT_WARNING("SramAt", "Received TLM_IGNORE_COMMAND or unsupported command");
        }

        trans.set_response_status(TLM_OK_RESPONSE);
    }
*/
    // --- Blocking (QEMU Default) ---
    void b_transport(tlm_generic_payload& trans, sc_time& delay) {
        execute_transaction(trans);
        delay += sc_time(10, SC_NS);
    }

    // --- Non-Blocking (AT mode) ---
    tlm_sync_enum nb_transport_fw(tlm_generic_payload& trans, tlm_phase& phase, sc_time& delay) {
        if (phase == BEGIN_REQ) {
            execute_transaction(trans);
            phase = END_REQ;
            return TLM_COMPLETED;
        }
        return TLM_ACCEPTED;
    }

private:
    std::map<uint64_t, uint8_t> m_mem;
};

#endif


/*
#ifndef SRAM_AT_H
#define SRAM_AT_H

#include <systemc>
#include <tlm>
#include <tlm_utils/simple_target_socket.h>
#include <map>
#include <string>
#include <sstream>

using namespace sc_core;
using namespace tlm;
using namespace std;

template <unsigned int ADDR_W = 32, unsigned int DATA_W = 32>
class SramAt : public sc_module {
public:
    tlm_utils::simple_target_socket<SramAt, DATA_W> socket;

    sc_signal<bool> activity_signal;
    
    SC_HAS_PROCESS(SramAt);

    SramAt(sc_module_name name) : sc_module(name), socket("socket") {
        socket.register_nb_transport_fw(this, &SramAt::nb_transport_fw);
        socket.register_b_transport(this, &SramAt::b_transport);
        activity_signal.write(false);

    }

    // --- Core Memory Logic ---
    void execute_transaction(tlm_generic_payload& trans) {

        activity_signal.write(!activity_signal.read());

        uint64_t adr = trans.get_address();
        unsigned char* ptr = trans.get_data_ptr();
        unsigned int len = trans.get_data_length();
        tlm_command cmd = trans.get_command();

        // Safety check for Address Width
        if (ADDR_W < 64 && adr >= (1ULL << ADDR_W)) {
            SC_REPORT_ERROR("SramAt", "Address out of range for defined ADDR_W");
            trans.set_response_status(TLM_ADDRESS_ERROR_RESPONSE);
            return;
        }

        if (cmd == TLM_READ_COMMAND) {
            for (unsigned int i = 0; i < len; i++) {
                ptr[i] = (m_mem.count(adr + i)) ? m_mem[adr + i] : 0x00;
            }
            
            // Log reading (Level: SC_DEBUG or SC_MEDIUM)
            std::stringstream ss;
            ss << "Read " << len << " bytes from Addr 0x" << std::hex << adr;
            SC_REPORT_INFO("SramAt", ss.str().c_str());

        } else if (cmd == TLM_WRITE_COMMAND) {
            for (unsigned int i = 0; i < len; i++) {
                m_mem[adr + i] = ptr[i];
            }

            std::stringstream ss;
            ss << "Write " << len << " bytes to Addr 0x" << std::hex << adr;
            SC_REPORT_INFO("SramAt", ss.str().c_str());

        } else {
            SC_REPORT_WARNING("SramAt", "Received TLM_IGNORE_COMMAND or unsupported command");
        }

        trans.set_response_status(TLM_OK_RESPONSE);
    }

    // --- Blocking (QEMU Default) ---
    void b_transport(tlm_generic_payload& trans, sc_time& delay) {
        execute_transaction(trans);
        // Small timing annotation for QEMU sync
        delay += sc_time(10, SC_NS);
    }

    // --- Non-Blocking (AT mode) ---
    tlm_sync_enum nb_transport_fw(tlm_generic_payload& trans, tlm_phase& phase, sc_time& delay) {
        if (phase == BEGIN_REQ) {
            execute_transaction(trans);
            phase = END_REQ;
            return TLM_COMPLETED;
        }
        return TLM_ACCEPTED;
    }

    sc_signal<bool>& get_activity_signal() { return activity_signal; }

private:
    std::map<uint64_t, uint8_t> m_mem;

 //  sc_signal<bool> activity_signal;

};

#endif
*/


/*
#ifndef SRAM_AT_H
#define SRAM_AT_H

#include <systemc>
#include <tlm>
#include <tlm_utils/simple_target_socket.h>
#include <map>
#include <iomanip>

using namespace sc_core;
using namespace tlm;
using namespace std;

template <unsigned int ADDR_W = 32, unsigned int DATA_W = 32>
class SramAt : public sc_module {
public:
    // The socket that receives traffic from QEMU/Zynq
    tlm_utils::simple_target_socket<SramAt, DATA_W> socket;

// Add this signal to represent activity
    sc_out<bool> activity_signal;

    SC_HAS_PROCESS(SramAt);

    SramAt(sc_module_name name) : sc_module(name), socket("socket") {
        // 1. Register Non-Blocking (for AT traffic)
        socket.register_nb_transport_fw(this, &SramAt::nb_transport_fw);
        
        // 2. Register Blocking (CRITICAL for QEMU/Iconnect compatibility)
        socket.register_b_transport(this, &SramAt::b_transport);
    }

    // --- Helper Function: Core Memory Logic ---
    // Defined once, used by both transport methods
    void execute_transaction(tlm_generic_payload& trans) {
  
        // Toggle the signal to show activity in GTKWave
        activity_signal.write(!activity_signal.read());
        
        sc_dt::uint64 adr = trans.get_address();
        unsigned char* ptr = trans.get_data_ptr();
        unsigned int len = trans.get_data_length();
        tlm_command cmd = trans.get_command();

        if (cmd == TLM_READ_COMMAND) {
            // Read Logic
            for (unsigned int i = 0; i < len; i++) {
                // If address exists in map, return data, else 0
                ptr[i] = (m_mem.count(adr + i)) ? m_mem[adr + i] : 0x00;
            }
            // Optional: Print debug only if needed (comment out for speed)
            // cout << "@" << sc_time_stamp() << " [SRAM] Read " << len << "B from 0x" << hex << adr << endl;
        } 
        else if (cmd == TLM_WRITE_COMMAND) {
            // Write Logic
            for (unsigned int i = 0; i < len; i++) {
                m_mem[adr + i] = ptr[i];
            }
            cout << "@" << sc_time_stamp() << " [SRAM] Write " << len << "B to 0x" << hex << adr << endl;
        }

        trans.set_response_status(TLM_OK_RESPONSE);
    }

    // --- Interface 1: Blocking Transport (Used by QEMU/Iconnect) ---
    void b_transport(tlm_generic_payload& trans, sc_time& delay) {
        execute_transaction(trans);
        // Add a small delay to keep simulation time moving
        delay += sc_time(10, SC_NS);
    }

    // --- Interface 2: Non-Blocking Transport (Your original AT logic) ---
    tlm_sync_enum nb_transport_fw(tlm_generic_payload& trans, tlm_phase& phase, sc_time& delay) {
        if (phase == BEGIN_REQ) {
            execute_transaction(trans);
            phase = END_REQ; // Complete immediately
            return TLM_COMPLETED;
        }
        return TLM_ACCEPTED;
    }

    void dump_usage() {
        cout << "\n--- Final Sparse Memory State ---" << endl;
        cout << "Total entries: " << dec << m_mem.size() << endl;
    }

private:
    // Changed key to uint64_t to safely handle ZynqMP 64-bit addresses
    std::map<uint32_t, uint8_t> m_mem;
};

#endif
*/

//working for ranges
/*
#ifndef SRAM_AT_H
#define SRAM_AT_H

#include <systemc>
#include <tlm>
#include <tlm_utils/simple_target_socket.h>
#include <map>

using namespace sc_core;
using namespace tlm;
using namespace std;

template <unsigned int ADDR_W = 32, unsigned int DATA_W = 32>
class SramAt : public sc_module {
public:
    tlm_utils::simple_target_socket<SramAt, DATA_W> socket;

    // User-defined range and safety limit
    const uint64_t START_ADDR = 0x100000;      // Simulation "Start" address
    const uint64_t END_ADDR   = 0x200000;      // Simulation "Stop" address (1MB range)
    const size_t   MAX_BYTES  = 1024 * 1024;   // Hard limit: 1MB of Host RAM usage

    SC_HAS_PROCESS(SramAt);

    SramAt(sc_module_name name) : sc_module(name), socket("socket") {
        socket.register_nb_transport_fw(this, &SramAt::nb_transport_fw);
    }

    tlm_sync_enum nb_transport_fw(tlm_generic_payload& trans, tlm_phase& phase, sc_time& delay) {
        if (phase == BEGIN_REQ) {
            uint64_t adr = trans.get_address();
            unsigned char* ptr = trans.get_data_ptr();
            unsigned int len = trans.get_data_length();

            // --- 1. START/STOP ADDRESS CHECK ---
            if (adr < START_ADDR || (adr + len) > END_ADDR) {
                SC_REPORT_ERROR("SRAM", "Address Out of Range!");
                trans.set_response_status(TLM_ADDRESS_ERROR_RESPONSE);
                return TLM_COMPLETED;
            }

            if (trans.get_command() == TLM_WRITE_COMMAND) {
                // --- 2. MEMORY USAGE LIMIT CHECK ---
                // If the map is about to exceed our host RAM limit
                if (m_mem.size() + len > MAX_BYTES) {
                    SC_REPORT_FATAL("SRAM", "Host RAM Safety Limit Exceeded! Stopping Simulation.");
                }

                for (unsigned int i = 0; i < len; i++) {
                    m_mem[adr + i] = ptr[i]; // Sparse allocation happens here
                }
                trans.set_response_status(TLM_OK_RESPONSE);
            } 
            else if (trans.get_command() == TLM_READ_COMMAND) {
                for (unsigned int i = 0; i < len; i++) {
                    ptr[i] = (m_mem.count(adr + i)) ? m_mem[adr + i] : 0x00;
                }
                trans.set_response_status(TLM_OK_RESPONSE);
            }

            phase = END_REQ; 
            return TLM_COMPLETED; 
        }
        return TLM_ACCEPTED;
    }

private:
    // Value changed to uint8_t for 1:1 byte efficiency
    std::map<uint64_t, uint8_t> m_mem; 
};

#endif
*/



//working for 

//#ifndef SRAM_AT_H
//#define SRAM_AT_H
//
//#include <systemc>
//#include <tlm>
//#include <tlm_utils/simple_target_socket.h>
//#include <map>
//#include <iomanip>
//
//using namespace sc_core;
//using namespace tlm;
//using namespace std;
//
//// User parameterized Address and Data widths
//template <unsigned int ADDR_W = 32, unsigned int DATA_W = 32>
//class SramAt : public sc_module {
//public:
//    tlm_utils::simple_target_socket<SramAt, DATA_W> socket;
//
//    SC_HAS_PROCESS(SramAt); //doest need but to perform sc_threads we need
//
//    SramAt(sc_module_name name) : sc_module(name), socket("socket") {
//        // Register the non-blocking forward transport
//        socket.register_nb_transport_fw(this, &SramAt::nb_transport_fw);
//    }
//
//    // Process the transaction immediately without latency
//    tlm_sync_enum nb_transport_fw(tlm_generic_payload& trans, tlm_phase& phase, sc_time& delay) {
//        
//        if (phase == BEGIN_REQ) {
//            uint32_t adr = trans.get_address();
//            unsigned char* ptr = trans.get_data_ptr();
//            unsigned int len = trans.get_data_length();
//
//            if (trans.get_command() == TLM_READ_COMMAND) {
//                    cout << "@" << sc_time_stamp() << " [SRAM] Reading " << len << " bytes from Addr 0x" << hex << adr << ": ";  /*modified for print*/
//
//                cout << "@" << sc_time_stamp() << " [SRAM] Instant Read at 0x" << hex << adr << ": ";
//                for (unsigned int i = 0; i < len; i++) {
//                    ptr[i] = (m_mem.count(adr + i)) ? m_mem[adr + i] : 0x00;
//                    cout << setfill('0') << setw(2) << (int)ptr[i] << " ";
//                }
//                cout << endl;
//            } 
//            else if (trans.get_command() == TLM_WRITE_COMMAND) {
//                    cout << "@" << sc_time_stamp() << " [SRAM] Writing " << len << " bytes to Addr 0x" << hex << adr << ": ";
//
//                cout << "@" << sc_time_stamp() << " [SRAM] Instant Write at 0x" << hex << adr << ": ";
//                for (unsigned int i = 0; i < len; i++) {
//                    m_mem[adr + i] = ptr[i];
//                    cout << setfill('0') << setw(2) << (int)ptr[i] << " ";
//                }
//                cout << " (Success)" << endl;
//            }
//
//            trans.set_response_status(TLM_OK_RESPONSE);
//
//            // In AT mode without latency, we can complete the phase immediately
//            phase = END_REQ; 
//            return TLM_COMPLETED; 
//        }
//        
//        return TLM_ACCEPTED;
//    }
//
//    // Optional: Keep the dump function for memory verification
//    void dump_usage() {
//        cout << "\n--- Final Sparse Memory State ---" << endl;
//        for (auto const& [addr, val] : m_mem) {
//            cout << "  Addr 0x" << hex << addr << " = 0x" << (int)val << endl;
//        }
//    }
//
//private:
//    std::map<uint32_t, uint8_t> m_mem;
//};
//
//#endif
//


//working
// #ifndef SRAM_AT_H
// #define SRAM_AT_H
// 
// #include <systemc>
// #include <tlm>
// #include <tlm_utils/simple_target_socket.h>
// #include <map>
// #include <queue>
// #include <iomanip>
// 
// using namespace sc_core;
// using namespace tlm;
// using namespace std;
// 
// template <unsigned int ADDR_W = 32, unsigned int DATA_W = 32>
// class SramAt : public sc_module {
// public:
//     tlm_utils::simple_target_socket<SramAt> socket;
// 
//     SC_HAS_PROCESS(SramAt);
// 
//     SramAt(sc_module_name name, sc_time lat = sc_time(10, SC_NS))
//         : sc_module(name), socket("socket"), m_latency(lat) {
//         
//         socket.register_nb_transport_fw(this, &SramAt::nb_transport_fw);
//         SC_THREAD(process_thread);
//     }
// 
//     // Fix: Use tlm_sync_enum explicitly
//     tlm_sync_enum nb_transport_fw(tlm_generic_payload& trans, tlm_phase& phase, sc_time& delay) {
//         if (phase == BEGIN_REQ) {
//             m_request_fifo.push(&trans);
//             m_event.notify();
//             
//             phase = END_REQ;
//             return TLM_UPDATED; 
//         }
//         return TLM_ACCEPTED;
//     }
// 
// private:
//     std::map<uint32_t, uint32_t> m_mem;
//     sc_time m_latency;
//     std::queue<tlm_generic_payload*> m_request_fifo;
//     sc_event m_event;
// 
//     void process_thread() {
//         while (true) {
//             if (m_request_fifo.empty()) wait(m_event);
//             
//             while (!m_request_fifo.empty()) {
//                 tlm_generic_payload* trans = m_request_fifo.front();
//                 m_request_fifo.pop();
// 
//                 wait(m_latency); // Simulated RAM access time
// 
//                 uint64_t adr = trans->get_address();
//                 unsigned char* ptr = trans->get_data_ptr();
//                 unsigned int len = trans->get_data_length();
// 
//                 if (trans->get_command() == TLM_READ_COMMAND) {
//                     cout << "@" << sc_time_stamp() << " [SRAM] Reading " << len << " bytes from Addr 0x" << hex << adr << ": ";    //modified for prints
//                     for (unsigned int i = 0; i < len; i++) {
//                         ptr[i] = (m_mem.count(adr + i)) ? m_mem[adr + i] : 0;
//                         cout << setfill('0') << setw(2) << (int)ptr[i] << " ";  /*modified for prints*/
//                     }
//                     cout << endl;    /*modified for prints*/
//                 }// else {
//                 else if (trans->get_command() == TLM_WRITE_COMMAND) {
//        /*modified for prints*/              cout << "@" << sc_time_stamp() << " [SRAM] Writing " << len << " bytes to Addr 0x" << hex << adr << ": ";
//                     for (unsigned int i = 0; i < len; i++) {
//                         m_mem[adr + i] = ptr[i];
//        /*modified for prints*/              cout << setfill('0') << setw(2) << (int)ptr[i] << " ";
//                     }
//         /*modified for prints*/             cout << " (Success)" << endl;
//                 }
// 
//                 trans->set_response_status(TLM_OK_RESPONSE);
// 
//                 tlm_phase phase = BEGIN_RESP;
//                 sc_time delay = SC_ZERO_TIME;
//                 socket->nb_transport_bw(*trans, phase, delay);
//             }
//         }
//     }
// };
// 
// #endif
