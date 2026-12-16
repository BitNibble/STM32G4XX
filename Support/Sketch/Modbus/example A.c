modbus_tcp_packet_t pkt = {0};

// 1. Fill header directly in wire order
pkt.header.transaction.fields.client_id = 1;
pkt.header.transaction.fields.seq_high  = 0x0;
pkt.header.transaction.fields.seq_low   = 0x2A; // Transaction 0x102A
pkt.header.length.bytes.high            = 0x00;
pkt.header.length.bytes.low             = 0x06; // 1 (Unit) + 5 (PDU) = 6 bytes
pkt.header.unit.fields.slave_addr       = 0x01;

// 2. Fill PDU directly in wire order (Read 2 registers starting at 0x0010)
pkt.pdu.function.fields.code                = 0x03;
pkt.pdu.data.read_req.start_address.bytes.high = 0x00;
pkt.pdu.data.read_req.start_address.bytes.low  = 0x10;
pkt.pdu.data.read_req.quantity.bytes.high      = 0x00;
pkt.pdu.data.read_req.quantity.bytes.low       = 0x02;

// 3. Transmit the exact 12 active bytes directly off the struct!
send(sock, &pkt, 12, 0);
