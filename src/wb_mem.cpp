#include "wb_mem.hpp"

wb_mem::wb_mem(sc_module_name name)
    : sc_module(name),
    clk("clk"),
    wbs_addr_i("addr"),
    wbs_data_i("data_w"),
    wbs_data_o("data_r"),
    wbs_we_i("we"),
    wbs_stb_i("stb"),
    wbs_ack_o("ack")
{
    wbs_ack_o.initialize(0);
    wbs_data_o.initialize(0);

    SC_METHOD(handle_bus);
    sensitive << clk.pos();

    SC_METHOD(form_resp);
    sensitive << clk.pos();

};

wb_mem::~wb_mem() { };

void wb_mem::handle_bus() {
    if (wbs_stb_i.read()) {
        if(wbs_we_i.read()) {
            config_mem[wbs_addr_i.read()] = wbs_data_i.read();
        } else {
            wbs_data_o.write(config_mem[wbs_addr_i]);
        }
    }
}

void wb_mem::form_resp() {
    if (wbs_ack_o.read()) {
        wbs_ack_o->write(0);
        print();
    } else if (wbs_stb_i->read()) {
        wbs_ack_o->write(1);
    } else {
        wbs_ack_o->write(0);
    }
}

void wb_mem::print() const{
    printf("new mem state\n");
    for (size_t i = 0; i < 8; ++i) {
        printf("\t");
        for (size_t j = 0; j < 8; ++j) {
            printf("%.2f ", config_mem[i*8+j]);
        }
        printf("\n");
    }
}