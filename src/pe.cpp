#include "pe.hpp"
#include "params.hpp"
#include <cstddef>

PE::PE(sc_module_name name) :
    sc_module(name),
    clk("clk"),
    wbs_addr_i("addr_i"),
    wbs_data_i("data_i"),
    wbs_data_o("data_o"),
    wbs_we_i("we_i"),
    wbs_stb_i("stb_i"),
    wbs_ack_o("ack_o"),
    s_axis_tdata("axis_tdata"),
    s_axis_tvalid("axis_tvalid"),
    s_axis_tready("axis_tready"),
    s_axis_tlast("axis_tlast"),
    m_axis_tdata("maxis_tdata"),
    m_axis_tvalid("maxis_tvalid"),
    m_axis_tready("maxis_tready"),
    m_axis_tlast("maxis_tlast")
{
    wbs_data_o.initialize(0);
    wbs_ack_o.initialize(0);
    s_axis_tready.initialize(0);

    SC_METHOD(main_proc);
    sensitive << clk.pos();

    SC_METHOD(handle_bus);
    sensitive << clk.pos();

    SC_METHOD(send_ack);
    sensitive << clk.pos();

}

PE::~PE() { };

void PE::mul() {
    res[0]=ws[0] * data.read();
    res[1]=ws[1] * data.read();
    res[2]=ws[2] * data.read();
    res[3]=ws[3] * data.read();
}

void PE::handle_bus() {
    if (wbs_stb_i.read()) {
        if(wbs_we_i.read()) {
            local_mem[wbs_addr_i.read()] = wbs_data_i.read();
        } else {
            wbs_data_o.write(local_mem[wbs_addr_i]);
        }
    }
}

void PE::send_ack() {
    if (wbs_ack_o.read()) {
        wbs_ack_o->write(0);
    } else if (wbs_stb_i->read()) {
        wbs_ack_o->write(1);
    } else {
        wbs_ack_o->write(0);
    }
}

void PE::main_proc() {
    switch (state) {
        case IDLE: // wait for transaction from IOctrl
            if (s_axis_tvalid->read()) {
                state = LOAD_FROM_MEM;
                std::cout << "[" << sc_time_stamp() << "] ";
                printf("%s mem\n", name()); // print distributed weights from ioctrl
                // print_mem();
            }
            m_axis_tdata->write(0);
            m_axis_tvalid.write(0);
            m_axis_tlast->write(0);
            s_axis_tready->write(0); // ? prob just reset
            break;
        case LOAD_FROM_MEM:
            m_axis_tlast->write(0);  // deassert source axis signals
            m_axis_tvalid->write(0); // (stop transfer to mux)
            m_axis_tdata.write(0);
            std::cout << "[" << sc_time_stamp() << "]";
            printf("%s loading weights from mem\n", name());
            loaded_w = layers[layer_cnt+1]/NUM_PE + (layers[layer_cnt+1] % NUM_PE != 0) - sent_words;
            loaded_w = std::min(loaded_w, NUM_MUL);
            load_history.push_back(loaded_w);
            for (int i = 0; i < layers[layer_cnt+1]/NUM_PE + (layers[layer_cnt+1] % NUM_PE != 0) - sent_words && i < NUM_MUL; i++) {
                ws[i] = local_mem[mem_idx++];
                printf("%.2f ", ws[i]);
            }
            printf("\n");

            if (sent_words != 0) state = SEND_RES;
            else state = GET_INPUT;

            break;
        case GET_INPUT:
            s_axis_tready->write(1);
            if (s_axis_tvalid->read() && s_axis_tready->read()) { // get input from ioctrl
                data.write(s_axis_tdata->read());
                std::cout << "[" << sc_time_stamp() << "]";
                printf("%s received data %f\n", name(), s_axis_tdata->read());
                input_cnt++;
                if (s_axis_tlast->read()) last_fl = true;
                state = SEND_RES;
                s_axis_tready->write(0); // deassert tready to stop input transmission
            }
            break;
        case SEND_RES:
            mul();
            m_axis_tdata->write(res[delay]); // start transfering multiplied data
            m_axis_tvalid->write(1);
            if (m_axis_tready.read() && m_axis_tvalid.read()) {
                delay++;
                sent_words++;
                m_axis_tdata->write(res[delay]); // start transfering multiplied data
                // else if for the case when you have to transfer more then 
                // 4 calculations per input
                if (delay == NUM_MUL-1 && sent_words < layers[layer_cnt + 1] / NUM_PE) {
                    delay = 0; 
                    sent_words++;
                    state = LOAD_FROM_MEM;
                    mul_cnt++;
                    transfer_cnt += NUM_MUL;
                    printf("sent %d words\n", sent_words);
                } else if (delay == NUM_MUL-1) {
                    m_axis_tlast->write(1);
                    sent_words = 0;
                    delay = 0;
                    mul_cnt++;
                    transfer_cnt += NUM_MUL;
                    if (last_fl) {
                        last_fl = false;
                        std::cout << "[" << sc_time_stamp() << "] ";
                        printf("%s going to idle\n", name());
                        state = IDLE;
                        layer_cnt++;
                        memset(ws, 0, sizeof(ws));
                    } else state = LOAD_FROM_MEM;
                }
            }
            break;
    }
}

void PE::print_mem() {
    for (size_t i = 0; i < 12; i++) {
        for (size_t j = 0; j < 12; j++) {
            printf("%.6f ", local_mem[i*12+j]);
        }
        printf("\n");
    }
    printf("\n");
}

float PE::get_avg_load() {
    float res = 0.0;
    for (size_t i = 0; i < load_history.size(); ++i) {
        res += (float)load_history[i];
    }
    res /= load_history.size();
    return res / NUM_MUL;
}