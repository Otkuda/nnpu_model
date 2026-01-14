#ifndef _AXIS_BROADCAST
#define _AXIS_BROADCAST

#include <systemc.h>
#include <params.hpp>

SC_MODULE(axis_broadcast) {
    sc_in<bool> clk;

    // axi stream input
    sc_in<float> s_axis_tdata;
    sc_in<bool>  s_axis_tvalid;
    sc_out<bool> s_axis_tready;
    sc_in<bool>  s_axis_tlast;
    
    // axi stream outputs
    sc_vector<sc_out<float>> m_axis_tdata;
    sc_vector<sc_out<bool>> m_axis_tvalid;
    sc_vector<sc_in<bool>>  m_axis_tready;
    sc_vector<sc_out<bool>> m_axis_tlast;
    
    SC_HAS_PROCESS(axis_broadcast);
    
    void main_proc();
    
    axis_broadcast(sc_module_name name);
    ~axis_broadcast();
    
    sc_signal<float> tdata_reg;
    sc_signal<bool>  tvalid_reg;
    sc_signal<bool>  tready_reg;
    sc_signal<bool> tlast_reg;

    private:
    bool sent[NUM_PE];
    bool all_sent = true;
};

#endif