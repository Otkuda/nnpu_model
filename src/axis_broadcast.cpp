#include "axis_broadcast.hpp"
#include <sysc/kernel/sc_module.h>

axis_broadcast::axis_broadcast(sc_module_name name) :
    sc_module(name),
    clk("clk_i"),
    s_axis_tdata("s_axis_tdata_i"),
    s_axis_tvalid("s_axis_tvalid_i"),
    s_axis_tready("s_axis_tready_o"),
    s_axis_tlast("s_axis_tlast_i"),
    m_axis_tdata("m_axis_tdata_o", NUM_PE),
    m_axis_tvalid("m_axis_tvalid_o", NUM_PE),
    m_axis_tready("m_axis_tready_i", NUM_PE),
    m_axis_tlast("m_axis_tlast_o", NUM_PE)
{
    s_axis_tready.initialize(0);
    SC_METHOD(main_proc);
    sensitive << clk.pos();
}

axis_broadcast::~axis_broadcast() {};

void axis_broadcast::main_proc() 
{
    for (int i = 0; i < NUM_PE; ++i) {
        m_axis_tvalid[i].write(s_axis_tvalid.read() && !sent[i]);
        m_axis_tdata[i].write(s_axis_tdata.read());
        m_axis_tlast[i].write(s_axis_tlast.read());
        
        if (m_axis_tvalid[i].read() && m_axis_tready[i].read()) {
            sent[i] = true;
        }
    }
    all_sent=true;
    for (int i = 0; i < NUM_PE; ++i)
        all_sent &= sent[i];
    
    s_axis_tready.write(all_sent);
    if (s_axis_tvalid.read() && all_sent) {
        for (int i = 0; i < NUM_PE; ++i) {
            sent[i] = false;
        }
    }
}