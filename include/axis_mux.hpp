#ifndef _AXIS_MUX
#define _AXIS_MUX

#include <sysc/kernel/sc_module.h>
#include <systemc.h>
#include "params.hpp"

SC_MODULE(axis_mux_mem) {
    sc_in<bool> clk;

    sc_port<sc_signal_in_if<float>, NUM_PE> s_axis_tdata_i;
    sc_port<sc_signal_in_if<bool>, NUM_PE> s_axis_tvalid_i;
    sc_port<sc_signal_out_if<bool>, NUM_PE> s_axis_tready_o;
    sc_port<sc_signal_in_if<bool>, NUM_PE> s_axis_tlast_i;

    sc_out<float> m_axis_tdata_o;
    sc_out<bool>  m_axis_tvalid_o;
    sc_in <bool>  m_axis_tready_i;
    sc_out<bool>  m_axis_tlast_o;

    sc_in<bool>   is_last_p;

    axis_mux_mem(sc_module_name name);
    ~axis_mux_mem();

    SC_HAS_PROCESS(axis_mux_mem);

    void main_proc();
    bool any_tvalid();
    void print_mem(unsigned int n);

    float mem[512] = {0.0};
    enum {
        FIND_MASTER,
        GET_DATA,
        IS_LAST,
        ACTIVATE, 
        SEND_OUTPUT
    } state = FIND_MASTER;

    int mem_idx[NUM_PE] = {0}; 
    std::vector<int> layers = {49, 14, 3};
    int current_layer = 0;
    int s_idx = 0;
    int master_idx = 0;
    int grant = 0;
    int last_cnt = 0;
};

#endif