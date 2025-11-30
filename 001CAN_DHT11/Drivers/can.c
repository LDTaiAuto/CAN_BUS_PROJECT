#include "can.h"

/**
 * CAN_Init
 * @param testMode: 0 = normal mode, 1 = loopback mode, 2 = silent-loopback mode
 */
void CAN_Init(uint8_t testMode)
{
    // 1. Bat clock cho CAN1 va GPIOA
    RCC->APB1ENR |= RCC_APB1ENR_CAN1EN;
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;

    // 2. Cau hinh chan GPIO PA11 (RX) va PA12 (TX)
    GPIO_Init(GPIOA, 11, GPIO_MODE_INPUT, GPIO_CNF_FLOATING);           // PA11 lam chan nhan (RX)
    GPIO_Init(GPIOA, 12, GPIO_MODE_OUTPUT_50MHz, GPIO_CNF_AF_PP);       // PA12 lam chan truyen (TX)

    // 3. Thoat che do Sleep neu dang o trang thai ngu
    CAN1->MCR &= ~CAN_MCR_SLEEP;
    while (CAN1->MSR & CAN_MSR_SLAK);   // Doi den khi bit SLAK = 0 (thoat sleep thanh cong)

    // 4. Vao che do khoi tao (Initialization mode)
    CAN1->MCR |= CAN_MCR_INRQ;
    while ((CAN1->MSR & CAN_MSR_INAK) == 0);   // Doi den khi INAK = 1 (vao init mode thanh cong)

    // 5. Cau hinh MCR (mode dieu khien)
    CAN1->MCR |= (CAN_MCR_ABOM | CAN_MCR_NART);
    // ABOM: Tu dong thoat che do Bus-Off
    // NART: Khong tu dong truyen lai neu bi loi (No Automatic Retransmission)

    // 6. Cau hinh toc do baud rate (Bit timing)
    // Toc do 500 kbps voi tan so PCLK1 = 36 MHz
    // Prescaler = 6, BS1 = 13, BS2 = 2, SJW = 1
    CAN1->BTR = (1 << 24) | (2 << 20) | (13 << 16) | ((6 - 1) & 0x3FF);

    // 7. Chon che do test
    CAN1->BTR &= ~(CAN_BTR_LBKM | CAN_BTR_SILM); // Xoa cac bit test truoc do
    if (testMode == 1)
        CAN1->BTR |= CAN_BTR_LBKM;                // Loopback mode (noi vong trong)
    else if (testMode == 2)
        CAN1->BTR |= (CAN_BTR_LBKM | CAN_BTR_SILM); // Silent + Loopback (test noi bo khong truyen ra bus)

    // 8. Thoat khoi Init mode, vao che do lam viec binh thuong
    CAN1->MCR &= ~CAN_MCR_INRQ;
    while (CAN1->MSR & CAN_MSR_INAK); // Doi den khi INAK = 0 (da thoat init mode)
}


// ====================== CAN TRANSMIT ===========================
uint8_t CAN_Transmit(uint32_t StdID, uint8_t *data, uint8_t len)
{
    uint8_t mailbox;

    // 1. Kiem tra mailbox trong (TME0/1/2)
    if (CAN1->TSR & CAN_TSR_TME0) mailbox = 0; 
    else if (CAN1->TSR & CAN_TSR_TME1) mailbox = 1; 
    else if (CAN1->TSR & CAN_TSR_TME2) mailbox = 2; 
    else return 0xFF; // Khong co mailbox trong

    CAN_TxMailBox_TypeDef *mb = &CAN1->sTxMailBox[mailbox]; 

    // 2. Cau hinh ID, IDE, RTR
    mb->TIR = 0;                         // Xoa cac bit cu
    mb->TIR = (StdID << 21);             // Standard ID (11 bit)
    mb->TIR &= ~(1u << 2);               // IDE = 0
    mb->TIR &= ~(1u << 1);               // RTR = 0 (Data frame)

    // 3. Do dai du lieu (DLC)
    mb->TDTR = len & 0x0F; 

    // 4. Ghi du lieu
    mb->TDLR = (data[0]) | (data[1] << 8) | (data[2] << 16) | (data[3] << 24); // 4 byte thap
    mb->TDHR = (data[4]) | (data[5] << 8) | (data[6] << 16) | (data[7] << 24); // 4 byte cao

    // 5. Bat dau truyen
    mb->TIR |= 1; // TXRQ = 1 

    return mailbox; 
}

// ====================== CAN RECEIVE ===========================
uint8_t CAN_Receive(uint8_t fifo, uint32_t *StdID, uint8_t *data)
{
    CAN_FIFOMailBox_TypeDef *rx = &CAN1->sFIFOMailBox[fifo]; 

    // 1. Kiem tra FIFO co du lieu khong
    if ((fifo == 0 && (CAN1->RF0R & 0x03) == 0) ||
        (fifo == 1 && (CAN1->RF1R & 0x03) == 0))
        return 0;
		
    // 2. Doc ID
    *StdID = (rx->RIR >> 21) & 0x7FF; 
		
    // 3. Doc du lieu
    uint32_t RDLR = rx->RDLR; 
    uint32_t RDHR = rx->RDHR; 
		
    for (int i = 0; i < 4; i++)
        data[i] = (RDLR >> (8 * i)) & 0xFF;   // 4 byte thap
    for (int i = 0; i < 4; i++)
        data[i + 4] = (RDHR >> (8 * i)) & 0xFF; // 4 byte cao
	
    // 4. Giai phong FIFO
    if (fifo == 0)
        CAN1->RF0R |= CAN_RF0R_RFOM0; 
    else 
        CAN1->RF1R |= CAN_RF1R_RFOM1; 
	
    return 1; 
}

// ====================== CAN FILTER CONFIG ===========================
void CAN_Filter_Set(uint8_t bank, uint32_t id, uint32_t mask, uint8_t mode, uint8_t fifo)
{
    // 1. Cho phep cau hinh filter
    CAN1->FMR |= CAN_FMR_FINIT;

    // 2. Tat tam thoi filter bank
    CAN1->FA1R &= ~(1 << bank);

    // 3. Chon FIFO
    if (fifo == 0)
        CAN1->FFA1R &= ~(1 << bank);
    else
        CAN1->FFA1R |= (1 << bank);

    // 4. Chon scale 32-bit
    CAN1->FS1R |= (1 << bank);

    // 5. Chon mode
    if (mode == 0)
        CAN1->FM1R &= ~(1 << bank);   // Mask mode
    else
        CAN1->FM1R |= (1 << bank);    // List mode

    // 6. Ghi ID va Mask (hoac ID1, ID2)
    if (mode == 0)  // Mask mode: FR1 = ID, FR2 = Mask
    {
        CAN1->sFilterRegister[bank].FR1 = (id << 21);
        CAN1->sFilterRegister[bank].FR2 = (mask << 21);
    }
    else             // List mode: FR1 = ID1, FR2 = ID2
    {
        CAN1->sFilterRegister[bank].FR1 = (id << 21);
        CAN1->sFilterRegister[bank].FR2 = (mask << 21);
    }

    // 7. Kich hoat filter
    CAN1->FA1R |= (1 << bank);

    // 8. Thoat cau hinh
    CAN1->FMR &= ~CAN_FMR_FINIT;
}

// Cau hinh ngat CAN 
void CAN_Interrupt_Init(void)
{
	// Ngat khi co frame moi 
	CAN1->IER |= CAN_IER_FMPIE0; 
	
	// Cho phep ngat NVIC 
	NVIC_EnableIRQ(USB_LP_CAN1_RX0_IRQn);  // RX FIFO 
}

