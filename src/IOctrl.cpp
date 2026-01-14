#include "IOctrl.hpp"
#include "params.hpp"
#include <fstream>
#include <sysc/kernel/sc_module.h>


IOctrl::IOctrl(sc_module_name name):
    sc_module(name),
    clk("clk"),
    wbm_addr_o("addr"),
    wbm_data_o("data_w"),
    wbm_data_i("data_r"),
    wbm_we_o("we"),
    wbm_stb_o("stb"),
    wbm_ack_i("ack"),
    m_axis_tdata("tdata"),
    m_axis_tvalid("tvalid"),
    m_axis_tready("tready"),
    m_axis_tlast("tlastt"),
    s_axis_tdata_i("s_tdata_i"),
    s_axis_tvalid_i("s_tvalid_i"),
    s_axis_tready_o("s_tready_o"),
    s_axis_tlast_i("s_tlast_i"),
    cu_signal("cu_sig"),
    start_fl("start_flag")
{
    wbm_addr_o.initialize(0);
    wbm_data_o.initialize(0);
    wbm_we_o.initialize(0);
    wbm_stb_o.initialize(0);
    m_axis_tdata.initialize(0);
    m_axis_tvalid.initialize(0);
    m_axis_tlast.initialize(0);

    SC_METHOD(wb_write);
    sensitive << clk.pos();

    SC_METHOD(wb_read);
    sensitive << clk.pos();

    SC_METHOD(get_params);
    sensitive << clk.pos();

    SC_METHOD(assign_ready);
    sensitive << m_axis_tready;
    
    SC_METHOD(assign_tlast);
    sensitive << input_cnt << m_axis_tready;
}

IOctrl::~IOctrl() { }

void IOctrl::wb_write() {
    // if ((cu_signal->read() && !wbm_stb_o->read()) || wbm_ack_i->read()) {
    //     wbm_stb_o->write(1);
    //     wbm_we_o->write(1);
    //     wbm_addr_o->write(c_addr.read());
    //     wbm_data_o->write(2.0);
    //     if (wbm_ack_i->read()) {
    //         wbm_stb_o->write(0);
    //         wbm_we_o->write(0);
    //         wbm_addr_o->write(0);
    //         wbm_data_o->write(0);
    //         c_addr.write(c_addr.read() + (1 << 16));
    //     }
    // }
}

void IOctrl::assign_ready() {

}

void IOctrl::wb_read() {

}

bool load_data(int &layers_n, std::vector<int> &layers, std::vector<float> &weights, std::vector<float> &input) {
    std::ifstream conf_f("./input/w14.txt");
    if (!conf_f) return false;
    
    conf_f >> layers_n;

    layers.resize(layers_n);
    
    for (int i = 0; i < layers_n; i++) {
        conf_f >> layers[i];
        printf("%d, ", layers[i]);
    }
    printf("\n");
    float weight;
    while (conf_f >> weight) {
        weights.push_back(weight);
    }
    conf_f.close();

    float in;
    std::ifstream inp_f("./input/data_in.txt");
    if (!inp_f) return false;
    while (inp_f >> in) {
        input.push_back(in);
    }
    inp_f.close();

    return true;
}

void IOctrl::get_params() {
    
    if (state == IDLE && start_fl.read()) {
        bool loaded = load_data(n_layers, layers, weights, input);
        if (loaded) { 
            std::cout << "[" << sc_time_stamp() << "]" << " Starting mem init\n";
            state = STORE_CONF;
        }
    }
    else if (state == STORE_CONF) {
        if (!wbm_stb_o->read()) {
            wbm_stb_o->write(1);
            wbm_we_o->write(1);
            wbm_data_o->write(layers[curr_addr]);
            wbm_addr_o->write(curr_addr++);
            waiting = true;
            std::cout << "[" << sc_time_stamp() << "]" << " Writing addr: " << curr_addr-1 << "\n" " Writing data: " << layers[curr_addr-1] << "\n";
        }
        if (wbm_ack_i->read() && waiting) {
            wbm_stb_o->write(0);
            wbm_we_o->write(0);
            wbm_addr_o->write(0);
            wbm_data_o->write(0);
            waiting = false;
        }
        
        if (curr_addr == n_layers && !waiting) {
            curr_addr = 0;
            state = DISTR_WEIGHTS;
        }
    }
    else if (state == DISTR_WEIGHTS) {
        if (!wbm_stb_o->read()) {
            wbm_stb_o->write(1);
            wbm_we_o->write(1);
            wbm_data_o->write(weights[w_idx]);
            wbm_addr_o->write(curr_addr + ((slave_cnt+1) << 16));
            printf("Slave n: %d\n", slave_cnt);
            std::cout << "[" << sc_time_stamp() << "]" << " Writing addr: " << curr_addr << "\n" " Writing data: " << weights[w_idx] << "\n";
            slave_cnt++;
            w_idx++;
            waiting = true;
        }
        if (wbm_ack_i->read() && waiting) {
            wbm_stb_o->write(0);
            wbm_we_o->write(0);
            wbm_addr_o->write(0);
            wbm_data_o->write(0);
            std::cout << "[" << sc_time_stamp() << "]\n";
            waiting = false;
        }
        
        if (slave_cnt == NUM_PE && !waiting) {
            inc_fl = 1;
            // printf("%d, %d, %d\n", w_idx, layers[curr_layer+1], neuron_cnt);
        }
        if ((w_idx-w_idx_prev) % layers[curr_layer+1] == 0 && !waiting) {
            // std::cout << "[" << sc_time_stamp() << "]";
            // printf("%d, %d, %d\n", w_idx, layers[curr_layer+1], neuron_cnt);
            neuron_cnt++;
            inc_fl = 1;
            w_idx_prev = w_idx;
        }
        if (neuron_cnt == layers[curr_layer] && !waiting) {
            neuron_cnt = 0;
            inc_fl = 1;
            curr_layer++;
        }
        if (inc_fl) {
            slave_cnt = 0;
            curr_addr++;
            inc_fl = 0;
        }
        if (curr_layer == n_layers -1 && !waiting) {
            state = SEND_INPUT;
            curr_layer = 0;
            std::cout << "[" << sc_time_stamp() << "]" << "init done\n";
        }
    } 
    else if (state == SEND_INPUT) {
        m_axis_tdata->write(input[input_cnt]);
        m_axis_tvalid->write(1);
        if (m_axis_tready->read() && m_axis_tvalid->read()) {
            std::cout << "[" << sc_time_stamp() << "]" << "Send data " << input_cnt << " " << input[input_cnt] << "\n";
            input_cnt.write(input_cnt.read() + 1);
            if (input_cnt==input.size()-1) {
                m_axis_tvalid->write(0);
                state = WAIT_OUTPUT;
                input_cnt.write(0);
                input.clear();
            }
        }
    } else if (state == WAIT_OUTPUT) {
        m_axis_tdata->write(0);
        input_cnt.write(0);
        s_axis_tready_o->write(1);
        if (s_axis_tready_o->read() && s_axis_tvalid_i->read()) {
            input.push_back(s_axis_tdata_i->read());
            std::cout << "[" << sc_time_stamp() << "] ";
            printf("%s received new data %.2f\n", name(), s_axis_tdata_i->read());
            if (s_axis_tlast_i->read()) {
                s_axis_tready_o->write(0);
                curr_layer++;
                if (curr_layer < layers.size() - 1) state = SEND_INPUT;
                else {
                    state = IDLE;
                    printf("DONE!\n, results:\n");
                    for (size_t i = 0; i < input.size(); ++i) {
                        printf("%.2f ", input[i]);
                    }
                }
            }
        }
    }
}

void IOctrl::assign_tlast() {
    m_axis_tlast = (input_cnt.read() == input.size()-1);
}