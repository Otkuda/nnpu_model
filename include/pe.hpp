#ifndef _PE
#define _PE

#include "params.hpp"
#include <sysc/kernel/sc_module.h>
#include <systemc.h>


SC_MODULE(PE) {
    sc_in<bool> clk;

    // WB slave
    sc_in <uint>  wbs_addr_i;
    sc_in <float> wbs_data_i;
    sc_out<float> wbs_data_o;
    sc_in <bool>  wbs_we_i;
    sc_in <bool>  wbs_stb_i;
    sc_out<bool>  wbs_ack_o;

    // AXIs sink
    sc_in<float> s_axis_tdata;
    sc_in<bool>  s_axis_tvalid;
    sc_out<bool> s_axis_tready;
    sc_in<bool>  s_axis_tlast;

    sc_out<float> m_axis_tdata;
    sc_out<bool>  m_axis_tvalid;
    sc_in<bool>   m_axis_tready;
    sc_out<bool>  m_axis_tlast;

    int num;

    SC_HAS_PROCESS(PE);

    void main_proc();
    void handle_bus();
    void send_ack();
    void mul();
    void print_mem();
    float get_avg_load();

    PE(sc_module_name name);
    ~PE();

    sc_signal<float> data;
    float ws[NUM_MUL] = {0.0};
    float res[NUM_MUL] = {0.0};
    std::vector<int> layers = {49, 14, 3};
    std::vector<int> load_history;
    int mem_idx=0;
    int sent_words = 0;
    bool last_fl = false;
    int loaded_w = 0;
    int transfer_cnt = 0;
    int mul_cnt = 0;

    private:
        enum {
            IDLE,
            LOAD_FROM_MEM,
            GET_INPUT,
            SEND_RES
        } state = IDLE;

        float local_mem[1024] = {0.0};
        int input_cnt=0;
        int layer_cnt=0;
        char delay = 0;
};

#endif