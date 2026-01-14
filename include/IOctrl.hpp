#ifndef _IOCTRL
#define _IOCTRL

#include <systemc.h>

SC_MODULE(IOctrl) {
    sc_in<bool> clk;

    // WB Master
    sc_out<uint>  wbm_addr_o;
    sc_out<float> wbm_data_o;
    sc_in<float> wbm_data_i;
    sc_out<bool>  wbm_we_o;
    sc_out<bool>  wbm_stb_o;
    sc_in <bool>  wbm_ack_i;

    // AXI-stream to PE
    sc_out<float> m_axis_tdata;
    sc_out<bool>  m_axis_tvalid;
    sc_in<bool>   m_axis_tready;
    sc_out<bool>  m_axis_tlast;
    
    // AXI-stream from mem_mux (next layer input)
    sc_in<float> s_axis_tdata_i;
    sc_in<bool>  s_axis_tvalid_i;
    sc_out<bool> s_axis_tready_o;
    sc_in<bool>  s_axis_tlast_i;

    // Control signals
    sc_in<bool> cu_signal;
    sc_in<bool> start_fl;

    sc_signal<bool> pe_ready;
    sc_signal<bool> pe_ready1;
    sc_signal<bool> pe_ready2;
    sc_signal<bool> pe_ready3;

    SC_HAS_PROCESS(IOctrl);

    void wb_write();
    void wb_read();
    void assign_tlast();
    void get_params();
    void assign_ready();

    IOctrl(sc_module_name name);
    ~IOctrl();

    sc_signal<uint> c_addr;
    sc_signal<uint> input_cnt;
    private:
    
    enum {
        IDLE,
        DATA_LOAD,
        STORE_CONF,
        DISTR_WEIGHTS,
        SEND_CONFIG,
        SEND_INPUT,
        WAIT_OUTPUT
    } state = IDLE;
    
    bool waiting = false;
    char slave_cnt = 0;
    int w_idx = 0;
    int n_layers = 0;
    int curr_addr=0;
    int curr_layer=0;
    int neuron_cnt = 0;
    int w_idx_prev = 0;
    bool inc_fl = 0;
    bool last_fl = 0;
    std::vector<int> layers;
    std::vector<float> weights;
    std::vector<float> input;

};

#endif