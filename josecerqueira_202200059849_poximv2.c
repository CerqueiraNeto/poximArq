//backup para poximv por CerqueiraNeto

// Standard integer library
#include <stdint.h>
// Standard library
#include <stdlib.h>
// Standard I/O library
#include <stdio.h>
#include <string.h>

#define CSR_MSTATUS 0x300
#define CSR_MIE     0x304
#define CSR_MTVEC   0x305
#define CSR_MEPC    0x341
#define CSR_MCAUSE  0x342
#define CSR_MTVAL   0x343
#define CSR_MIP     0x344

enum {IDX_MSTATUS, IDX_MIE, IDX_MTVEC, IDX_MEPC, IDX_MCAUSE, IDX_MTVAL, IDX_MIP};

uint32_t c[7] = {0};

int csr_to_index(uint16_t csr) {
    switch(csr) {
        case CSR_MSTATUS: return IDX_MSTATUS;
        case CSR_MIE:     return IDX_MIE;
        case CSR_MTVEC:   return IDX_MTVEC;
        case CSR_MEPC:    return IDX_MEPC;
        case CSR_MCAUSE:  return IDX_MCAUSE;
        case CSR_MTVAL:   return IDX_MTVAL;
        case CSR_MIP:     return IDX_MIP;
        default: return -1; 
    }
}


/**
 * Main function
 * @param argc	Numero de argumentos na linha de comando
 * @param argv	Argumentos na linha de comando
 * @return		Retorna o status de execucao do programa
 */

int main(int argc, char* argv[]) {
	FILE* input = fopen(argv[1], "r");
	FILE* output = fopen(argv[2], "w");
	// FILE* terminal_in = fopen(argv[3], "r");  // OPTIONAL
	// FILE* terminal_out = fopen(argv[4], "w"); // OPTIONAL
	
	if (input == NULL) {
    perror("Erro ao abrir entrada");
    	return 1;
	}
	if (output == NULL) {
		perror("Erro ao abrir saida");
		return 1;
	}
	
	// Setting memory offset to 0x80000000
	const uint32_t offset = 0x80000000;
	
	// Creating 32 registers initialized with zero and labels
	uint32_t x[32] = { 0 };	
	const char* x_label[32] = { "zero", "ra", "sp", "gp", "tp", "t0", "t1", "t2", "s0", "s1", "a0", "a1", "a2", "a3", "a4", "a5", "a6", "a7", "s2", "s3", "s4", "s5", "s6", "s7", "s8", "s9", "s10", "s11", "t3", "t4", "t5", "t6" };
	const char* csr_label[7] = {"mstatus","mie", "mtvec", "mepc", "mcause", "mtval", "mip"};
	
	// Creating pc register initialized with memory offset
	uint32_t pc = offset, data = 0, address = 0, index = 0;
	uint32_t simm = 0;
	uint64_t mul = 0;
	// Creating 32 KiB memory for both data and instructions
	uint8_t* mem = (uint8_t*)(malloc(32 * 1024));
   


	// Reading memory contents from input hexadecimal file

    char linha[48];
    uint32_t i = 0;

    while (fgets(linha, sizeof(linha), input) != NULL) {
        // Se a linha começa com '@', ela define o novo endereço
		if (linha[0] == '@') {
            sscanf(linha + 1, "%x", &i);
            continue;
        }

        // Caso contrário, processar os byte1s da linha
        char* ptr = linha;
        unsigned int byte;
		
		//Enquanto conseguir ler byte1s da linha
        while (sscanf(ptr, "%x", &byte) == 1) {
				mem[i - offset] = (uint8_t)byte;
				printf("mem[0x%08x - offset] = 0x%02x\n", i, byte);
            	i++;

            // Avança para o próximo byte1
            while (*ptr && *ptr != ' ' && *ptr != '\n') ptr++; //avança ate o final do numero hexadecimal atual
            while (*ptr == ' ') ptr++; //pula espaços para chegar ao prox hexadecimal
        }
    }
	c[IDX_MTVEC] = 0x80000004;
	// Setando condicao de running
	uint8_t run = 1;
	// Loop enquanto a condicao e True
	while(run) {
		if (pc < offset || pc >= offset + 32*1024) {
            c[IDX_MEPC] = pc;
            c[IDX_MCAUSE] = 1; // Instruction access fault
            c[IDX_MTVAL] = pc;
            fprintf(output, ">exception:instruction_fault          cause=0x%08x,epc=0x%08x,tval=0x%08x\n", 
                    c[IDX_MCAUSE], c[IDX_MEPC], c[IDX_MTVAL]);
            pc = c[IDX_MTVEC];
            continue;
        }



		// Reading instruction from memory (4 byte1 alignment)
		const uint32_t instruction = ((uint32_t*)(mem))[(pc - offset) >> 2];
		// Retrieving instruction opcode (6:0)
		const uint8_t opcode = instruction & 0b1111111;
		// Retrieving instruction fields
		const uint8_t funct7 = instruction >> 25;
		const uint16_t imm = instruction >> 20; 
		const uint8_t uimm = (instruction & (0b11111 << 20)) >> 20; //rs2,shamt
		const uint8_t rs1 = (instruction & (0b11111 << 15)) >> 15;
		const uint8_t funct3 = (instruction & (0b111 << 12)) >> 12;
		const uint8_t rd = (instruction & (0b11111 << 7)) >> 7;
		const uint32_t imm20 = ((instruction >> 31) << 19) | (((instruction & (0b11111111 << 12)) >> 12) << 11) | (((instruction & (0b1 << 20)) >> 20) << 10) | ((instruction & (0b1111111111 << 21)) >> 21);
		const uint32_t immu = instruction & 0xFFFFF000;
		const uint16_t imms = (((instruction & (0b1111111 << 25)) >> 25) << 5) | ((instruction & (0b11111 << 7)) >> 7);
		const uint16_t immb = ((instruction >> 31) << 11) | (((instruction & (0b1 << 7)) >> 7) << 10) | (((instruction & (0b111111 << 25)) >> 25) << 4) | ((instruction & (0b1111 << 8)) >> 8);
	

		switch(opcode) {
		
			// R type (0110011)
			case 0b0110011:

			// add (R-Type)
				if(funct3 == 0b000 && funct7 == 0b0000000) {
					data = x[rs1] + x[uimm];
					fprintf(output, "0x%08x:add    %s,%s,%s\t\t  %s=0x%08x+0x%08x=0x%08x\n", pc, x_label[rd], x_label[rs1], x_label[uimm], x_label[rd], x[rs1], x[uimm], data);
					if (rd != 0) x[rd] = data;
				}

			// sub (R-Type)	
				if(funct3 == 0b000 && funct7 == 0b0100000) {
					data = x[rs1] - x[uimm];
					fprintf(output, "0x%08x:sub    %s,%s,%s        %s=0x%08x-0x%08x=0x%08x\n", pc, x_label[rd], x_label[rs1], x_label[uimm], x_label[rd], x[rs1], x[uimm], data);
					if (rd != 0) x[rd] = data;
				}

			// mul (R-Type)
				if(funct3 == 0b000 && funct7 == 0b0000001) {
					mul = (uint64_t)x[rs1] * (uint64_t)x[uimm];
					data = (uint32_t)(mul & 0xFFFFFFFF);
					fprintf(output, "0x%08x:mul    %s,%s,%s            %s=0x%08x*0x%08x=0x%08x\n", pc, x_label[rd], x_label[rs1], x_label[uimm], x_label[rd], x[rs1], x[uimm], data);
					if(rd != 0) x[rd] = data;
				}
			
			//mulh (R-Type)
				if(funct3 == 0b001 && funct7 == 0b0000001) {
					int32_t rs1_s = (int32_t)x[rs1];
					int32_t rs2_s = (int32_t)x[uimm];
					mul = (uint64_t)rs1_s * (uint64_t)rs2_s;
					data = (uint32_t)(mul >> 32);
					fprintf(output, "0x%08x:mulh   %s,%s,%s            %s=0x%08x*0x%08x=0x%08x\n", pc, x_label[rd], x_label[rs1], x_label[uimm], x_label[rd], rs1_s, rs2_s, data);
					if(rd != 0) x[rd] = data;
				}

			// mulhsu (R-Type)
				if(funct3 == 0b010 && funct7 == 0b0000001) {
					int32_t rs1_s = (int32_t)x[rs1];
					mul = (uint64_t)rs1_s * (uint64_t)x[uimm];
					data = (uint32_t)(mul >> 32);
					fprintf(output, "0x%08x:mulhsu %s,%s,%s            %s=0x%08x*0x%08x=0x%08x\n", pc, x_label[rd], x_label[rs1], x_label[uimm], x_label[rd], rs1_s, x[uimm], data);
					if(rd != 0) x[rd] = data;
				}

			// mulhu (R-Type)
				if(funct3 == 0b011 && funct7 == 0b0000001) {
					mul = (uint64_t)x[rs1] * (uint64_t)x[uimm];
					data = (uint32_t)(mul >> 32);
					fprintf(output, "0x%08x:mulhu  %s,%s,%s            %s=0x%08x*0x%08x=0x%08x\n", pc, x_label[rd], x_label[rs1], x_label[uimm], x_label[rd], x[rs1], x[uimm], data);
					if(rd != 0) x[rd] = data;
				}

			// div (R-Type)						
				if (funct3 == 0b100 && funct7 == 0b0000001) {
					int32_t rs1_s = (int32_t)x[rs1];
					int32_t rs2_s = (int32_t)x[uimm];
					if (rs2_s == 0) {
						data = 0xFFFFFFFF; // resultado definido quando há divisão por zero
						fprintf(output, "0x%08x:div    %s,%s,%s            %s=0x%08x/0x%08X=0x%08x\n", pc, x_label[rd], x_label[rs1], x_label[uimm], x_label[rd], rs1_s, rs2_s, data);
					}
					
					else {
						data = rs1_s / rs2_s;
						fprintf(output, "0x%08x:div    %s,%s,%s            %s=0x%08x/0x%08x=0x%08x\n", pc, x_label[rd], x_label[rs1], x_label[uimm], x_label[rd], rs1_s, rs2_s, data);
					}
					if (rd != 0) x[rd] = data;
				}

			// divu (R-Type)
				if (funct3 == 0b101 && funct7 == 0b0000001) {				
					if (x[uimm] == 0) {
						data = 0xFFFFFFFF; // resultado definido quando há divisão por zero
						fprintf(output, "0x%08x:divu   %s,%s,%s            %s=0x%08x/0x%08x=0x%08x\n", pc, x_label[rd], x_label[rs1], x_label[uimm], x_label[rd], x[rs1], x[uimm], data);
					} else {
						data = x[rs1] / x[uimm];
						fprintf(output, "0x%08x:divu   %s,%s,%s            %s=0x%08x/0x%08x=0x%08x\n", pc, x_label[rd], x_label[rs1], x_label[uimm], x_label[rd], x[rs1], x[uimm], data);
					}
					if (rd != 0) x[rd] = data;
				}

			// rem (R-Type)
				if (funct3 == 0b110 && funct7 == 0b0000001){
					int32_t rs1_s = (int32_t)x[rs1];
					int32_t rs2_s = (int32_t)x[uimm];	
					if(rs2_s == 0){
						data = rs1_s;
						fprintf(output, "0x%08x:rem    %s,%s,%s            %s=0x%08x%%0x%08x=0x%08x\n", pc, x_label[rd], x_label[rs1], x_label[uimm], x_label[rd], rs1_s, rs2_s, data);
					}			
					else{
						data = rs1_s % rs2_s;
						fprintf(output, "0x%08x:rem    %s,%s,%s            %s=0x%08x%%0x%08x=0x%08x\n", pc, x_label[rd], x_label[rs1], x_label[uimm], x_label[rd], rs1_s, rs2_s, data);
					}
					if (rd != 0) x[rd] = data;
				}

			// remu (R-Type)
				if (funct3 == 0b111 && funct7 == 0b0000001){
					if(x[uimm] == 0){
						data = x[rs1];
						fprintf(output, "0x%08x:remu   %s,%s,%s            %s=0x%08x%%0x%08x=0x%08x\n", pc, x_label[rd], x_label[rs1], x_label[uimm], x_label[rd], x[rs1], x[uimm], data);
					}
					else{
						data = x[rs1] % x[uimm];
						fprintf(output, "0x%08x:remu   %s,%s,%s            %s=0x%08x%%0x%08x=0x%08x\n", pc, x_label[rd], x_label[rs1], x_label[uimm], x_label[rd], x[rs1], x[uimm], data);
					}
					if (rd != 0) x[rd] = data;
				}

			// and (R-Type)
				if(funct3 == 0b111 && funct7 == 0b0000000){
					data = x[rs1] & x[uimm];
					fprintf(output, "0x%08x:and   %s,%s,%s        %s=0x%08x&0x%08x=0x%08x\n", pc, x_label[rd], x_label[rs1], x_label[uimm], x_label[rd], x[rs1], x[uimm], data);
					if (rd != 0) x[rd] = data;
				}

			// or (R-Type)
				if(funct3 == 0b110 && funct7 == 0b0000000){
					data = x[rs1] | x[uimm];
					fprintf(output, "0x%08x:or   %s,%s,%s        %s=0x%08x|0x%08x=0x%08x\n", pc, x_label[rd], x_label[rs1], x_label[uimm], x_label[rd], x[rs1], x[uimm], data);
					if (rd != 0) x[rd] = data;
				}
			
			// xor (R-Type)
				if(funct3 == 0b100 && funct7 == 0b0000000){
					data = x[rs1] ^ x[uimm];
					fprintf(output, "0x%08x:xor   %s,%s,%s        %s=0x%08x^0x%08x=0x%08x\n", pc, x_label[rd], x_label[rs1], x_label[uimm], x_label[rd], x[rs1], x[uimm], data);
					if (rd != 0) x[rd] = data;
				}

			// sll (R-Type)
				if(funct3 == 0b001 && funct7 == 0b0000000){
					uint32_t shift = x[uimm] & 0x1F;
					data = x[rs1] << shift;
					fprintf(output,"0x%08x:sll   %s,%s,%s        %s=0x%08x<<%u=0x%08x\n", pc, x_label[rd], x_label[rs1], x_label[uimm], x_label[rd], x[rs1], shift, data);
					if(rd != 0) x[rd] = data;
				}

			// srl (R-Type)
				if(funct3 == 0b101 && funct7 == 0b0000000){
					uint32_t shift = x[uimm] & 0x1F;
					data = x[rs1] >> shift;
					fprintf(output,"0x%08x:srl   %s,%s,%s        %s=0x%08x>>%u=0x%08x\n", pc, x_label[rd], x_label[rs1], x_label[uimm], x_label[rd], x[rs1], shift, data);
					if(rd != 0) x[rd] = data;
				}

			// sra (R-Type)
				if(funct3 == 0b101 && funct7 == 0b0100000){
					uint32_t shift = x[uimm] & 0x1F;
					int32_t rs1_s = (int32_t)x[rs1];
					data = (int32_t)(rs1_s >> shift);
					fprintf(output,"0x%08x:sra   %s,%s,%s        %s=0x%08x>>>%u=0x%08x\n", pc, x_label[rd], x_label[rs1], x_label[uimm], x_label[rd], x[rs1], shift, data);
					if(rd != 0) x[rd] = data;
				}

			// slt (R-Type)	
				if(funct3 == 0b010 && funct7 == 0b0000000){
					int32_t rs1_s = (int32_t)x[rs1];
    				int32_t rs2_s = (int32_t)x[uimm];
					data = (rs1_s < rs2_s) ? 1 : 0;
					fprintf(output,"0x%08x:slt   %s,%s,%s         %s=(0x%08x<0x%08x)=%u\n", 
						pc, x_label[rd], x_label[rs1], x_label[uimm], x_label[rd], rs1_s, rs2_s, data);
					if(rd != 0) x[rd] = data;
				}

			// sltu (R-Type)
				if(funct3 == 0b011 && funct7 == 0b0000000){
					data = (x[rs1] < x[uimm]) ? 1 : 0;
					fprintf(output,"0x%08x:sltu   %s,%s,%s         %s=(0x%08x<0x%08x)=%u\n", pc, x_label[rd], x_label[rs1], x_label[uimm], x_label[rd], x[rs1], x[uimm], data);
					if(rd != 0) x[rd] = data;
				}


				break;


			// I type (0010011)
			case 0b0010011:

			// slli (I-Type)
				if(funct3 == 0b001 && funct7 == 0b0000000) {
					
					// Calculating operation data
					data = x[rs1] << uimm;
					
					// Outputting instruction to console
					fprintf(output,"0x%08x:slli   %s,%s,%u        %s=0x%08x<<%u=0x%08x\n", pc, x_label[rd], x_label[rs1], imm, x_label[rd], x[rs1], imm, data);
					
					// Updating register if not x[0] (zero)
					if(rd != 0) x[rd] = data;
				}

			// srli (I-Type)
				if(funct3 == 0b101 && funct7 == 0b0000000) {
					
					// Calculating operation data
					data = x[rs1] >> uimm;
					
					// Outputting instruction to console
					fprintf(output,"0x%08x:srli   %s,%s,%u        %s=0x%08x>>%u=0x%08x\n", pc, x_label[rd], x_label[rs1], imm, x_label[rd], x[rs1], imm, data);
					
					// Updating register if not x[0] (zero)
					if(rd != 0) x[rd] = data;
				}

			// srai (I-Type)
				if(funct3 == 0b101 && funct7 == 0b0100000){
					int32_t rs1_s = (int32_t)x[rs1];
					data = rs1_s >> uimm;
					fprintf(output,"0x%08x:srai   %s,%s,%u        %s=0x%08x>>>%u=0x%08x\n", pc, x_label[rd], x_label[rs1], imm, x_label[rd], rs1_s, imm, data);
					if(rd != 0) x[rd] = data;
				}
			
			// slti (I-Type)
				if(funct3 == 0b010){
					simm = (imm >> 11) ? (0xFFFFF000 | imm) : imm;
					int32_t rs1_s = (int32_t)x[rs1]; 
					data = (rs1_s < simm) ? 1 : 0;
					fprintf(output,"0x%08x:slti   %s,%s,0x%03x         %s=(0x%08x<0x%08x)=%u\n", pc, x_label[rd], x_label[rs1], imm, x_label[rd], rs1_s, simm, data);
					if(rd != 0) x[rd] = data;
				}

			// sltiu (I-Type)
				if(funct3 == 0b011){
					simm = (imm >> 11) ? (0xFFFFF000 | imm) : imm;
					data = (x[rs1] < simm) ? 1 : 0;
					fprintf(output,"0x%08x:sltiu   %s,%s,0x%03x         %s=(0x%08x<0x%08x)=%u\n", pc, x_label[rd], x_label[rs1], imm, x_label[rd], x[rs1], simm, data);
					if(rd != 0) x[rd] = data;
				}

			//addi (I-Type)
				if (funct3 == 0b000) {
					//simm = (imm >> 11) ? (0xFFFFF000) : (imm);
					simm = (imm >> 11) ? (0xFFFFF000 | imm) : imm;

					data = x[rs1] + simm;

					fprintf(output, "0x%08x:addi   %s,%s,0x%03x\t\t  %s=0x%08x+0x%08x=0x%08x\n", pc, x_label[rd], x_label[rs1], imm, x_label[rd], x[rs1], simm, data);
					if (rd != 0) x[rd] = data;
				}

			// andi (I-Type)
				if (funct3 == 0b111){
					simm = (imm >> 11) ? (0xFFFFF000 | imm) : imm;
					data = x[rs1] & simm;
					fprintf(output, "0x%08x:andi   %s,%s,0x%03x         %s=0x%08x&0x%08x=0x%08x\n", pc, x_label[rd], x_label[rs1], imm, x_label[rd], x[rs1], simm, data);
					if (rd != 0) x[rd] = data;
				}

			// ori (I-Type)
				if (funct3 == 0b110){
					simm = (imm >> 11) ? (0xFFFFF000 | imm) : imm;
					data = x[rs1] | simm;
					fprintf(output, "0x%08x:ori   %s,%s,0x%03x         %s=0x%08x|0x%08x=0x%08x\n", pc, x_label[rd], x_label[rs1], imm, x_label[rd], x[rs1], simm, data);
					if (rd != 0) x[rd] = data;
				}

			// xori (I-Type)
				if (funct3 == 0b100){
					simm = (imm >> 11) ? (0xFFFFF000 | imm) : imm;
					data = x[rs1] ^ simm;
					fprintf(output, "0x%08x:xori   %s,%s,0x%03x         %s=0x%08x^0x%08x=0x%08x\n", pc, x_label[rd], x_label[rs1], imm, x_label[rd], x[rs1], simm, data);
					if (rd != 0) x[rd] = data;
				}
				break;

			// I-Type (0000011)
			case 0b0000011:
				
			simm = (imm >> 11) ? (0xFFFFF000 | imm) : imm;
			
			
			// lb (I-Type)
				if(funct3 == 0b000){
					int32_t rs1_s = (int32_t)x[rs1];
					address = rs1_s + simm;
    				index = address - offset;
					if (address < offset || address >= offset + 32*1024) {
						c[IDX_MEPC] = pc;
						c[IDX_MCAUSE] = 5; // Load access fault
						c[IDX_MTVAL] = address;
						fprintf(output, ">exception:load_fault                 cause=0x%08x,epc=0x%08x,tval=0x%08x\n", 
								c[IDX_MCAUSE], c[IDX_MEPC], c[IDX_MTVAL]);
						pc = c[IDX_MTVEC];
						continue;
					}
					
					uint8_t byte1 = mem[index];
					uint32_t simmbyte1 = (byte1 >> 7) ? (0xFFFFFF00 | byte1) : byte1;


					fprintf(output, "0x%08x:lb     %s,0x%03x(%s)\t    %s=mem[0x%08x]=0x%08x\n", pc, x_label[rd], imm, x_label[rs1], x_label[rd], address, simmbyte1);
        			
					if (rd != 0) x[rd] = simmbyte1;

				}

			// lbu (I-Type)
				if(funct3 == 0b100){
					address = x[rs1] + simm;
    				index = address - offset;

					if (address < offset || address >= offset + 32*1024) {
                    c[IDX_MEPC] = pc;
                    c[IDX_MCAUSE] = 5; // Load access fault
                    c[IDX_MTVAL] = address;
                    fprintf(output, ">exception:load_fault                 cause=0x%08x,epc=0x%08x,tval=0x%08x\n", 
                            c[IDX_MCAUSE], c[IDX_MEPC], c[IDX_MTVAL]);
                    pc = c[IDX_MTVEC];
                    continue;
                 }
               
					
					uint8_t byte1 = mem[index];

					fprintf(output, "0x%08x:lbu     %s,0x%03x(%s)\t    %s=mem[0x%08x]=0x%08x\n", pc, x_label[rd], imm, x_label[rs1], x_label[rd], address, byte1);
        			
					if (rd != 0) x[rd] = byte1;

				}


			// lh (I-Type)
				if(funct3 == 0b001){
					int32_t rs1_s = (int32_t)x[rs1];
					address = rs1_s + simm;
    				index = address - offset;

					if (address < offset || address >= offset + 32*1024) {
                    c[IDX_MEPC] = pc;
                    c[IDX_MCAUSE] = 5; // Load access fault
                    c[IDX_MTVAL] = address;
                    fprintf(output, ">exception:load_fault                 cause=0x%08x,epc=0x%08x,tval=0x%08x\n", 
                            c[IDX_MCAUSE], c[IDX_MEPC], c[IDX_MTVAL]);
                    pc = c[IDX_MTVEC];
                    continue;
                }
                
					
					uint16_t half = mem[index] | (mem[index + 1] << 8);
					uint32_t simmhalf = (half >> 15) ? (0xFFFF0000 | half) : half;

					fprintf(output, "0x%08x:lh     %s,0x%03x(%s)\t    %s=mem[0x%08x]=0x%08x\n", pc, x_label[rd], imm, x_label[rs1], x_label[rd], address, simmhalf);
        			
					if (rd != 0) x[rd] = simmhalf;

				}

			// lhu (I-Type)
				if(funct3 == 0b101){
					address = x[rs1] + simm;
    				index = address - offset;

					if (address < offset || address >= offset + 32*1024) {
                    c[IDX_MEPC] = pc;
                    c[IDX_MCAUSE] = 5; // Load access fault
                    c[IDX_MTVAL] = address;
                    fprintf(output, ">exception:load_fault                 cause=0x%08x,epc=0x%08x,tval=0x%08x\n", 
                            c[IDX_MCAUSE], c[IDX_MEPC], c[IDX_MTVAL]);
                    pc = c[IDX_MTVEC];
                    continue;
                }
                
					
					uint16_t half = mem[index] | (mem[index + 1] << 8);

					fprintf(output, "0x%08x:lhu     %s,0x%03x(%s)\t    %s=mem[0x%08x]=0x%08x\n", pc, x_label[rd], imm, x_label[rs1], x_label[rd], address, half);
        			
					if (rd != 0) x[rd] = half;

				}
			
	
			// lw (I-Type)
				if(funct3 == 0b010){
					address = x[rs1] + simm;
    				index = address - offset;

					if (address < offset || address >= offset + 32*1024) {
                    c[IDX_MEPC] = pc;
                    c[IDX_MCAUSE] = 5; // Load access fault
                    c[IDX_MTVAL] = address;
                    fprintf(output, ">exception:load_fault                 cause=0x%08x,epc=0x%08x,tval=0x%08x\n", 
                            c[IDX_MCAUSE], c[IDX_MEPC], c[IDX_MTVAL]);
                    pc = c[IDX_MTVEC];
                    continue;
                	}
                
					
					uint32_t word = mem[index] | (mem[index + 1] << 8) | (mem[index + 2] << 16) | (mem[index + 3] << 24);

					fprintf(output, "0x%08x:lw     %s,0x%03x(%s)\t    %s=mem[0x%08x]=0x%08x\n", pc, x_label[rd], imm, x_label[rs1], x_label[rd], address, word);
        			if (rd != 0) x[rd] = word;

				}
				break;

			// S-Type (0100011)	
			case 0b0100011:

				simm = (imms >> 11) ? (0xFFFFF000 | imms) : imms;
			
			
			// sb (S-Type)
				if(funct3 == 0b000){
					address = x[rs1] + simm;
					data = (uint8_t)(x[uimm & 0xFF]);
					index = address - offset;

					if (address < offset || address >= offset + 32*1024) {
                    c[IDX_MEPC] = pc;
                    c[IDX_MCAUSE] = 7; // Store access fault
                    c[IDX_MTVAL] = address;
                    fprintf(output, ">exception:store_fault                cause=0x%08x,epc=0x%08x,tval=0x%08x\n", 
                            c[IDX_MCAUSE], c[IDX_MEPC], c[IDX_MTVAL]);
                    pc = c[IDX_MTVEC];
                    continue;
                	}


					mem[index] = data;

					fprintf(output, "0x%08x:sb     %s,0x%03x(%s)\t  mem[0x%08x]=0x%02x\n", pc, x_label[uimm], imms, x_label[rs1], address, data);

				}

			// sh (S-Type)
				if(funct3 == 0b001){
					address = x[rs1] + simm;
					data = (uint16_t)(x[uimm & 0xFFFF]);
					index = address - offset;

					if (address < offset || address >= offset + 32*1024) {
                    c[IDX_MEPC] = pc;
                    c[IDX_MCAUSE] = 7; // Store access fault
                    c[IDX_MTVAL] = address;
                    fprintf(output, ">exception:store_fault                cause=0x%08x,epc=0x%08x,tval=0x%08x\n", 
                            c[IDX_MCAUSE], c[IDX_MEPC], c[IDX_MTVAL]);
                    pc = c[IDX_MTVEC];
                    continue;
                	}

					mem[index] = (data & 0x00FF);
					mem[index + 1] = (data & 0xFF00) >> 8;

					fprintf(output, "0x%08x:sh     %s,0x%03x(%s)\t  mem[0x%08x]=0x%04x\n", pc, x_label[uimm], imms, x_label[rs1], address, data);

				}
				
			// sw (S-Type)
				if(funct3 == 0b010){
					address = x[rs1] + simm;
					data = x[uimm];
					index = address - offset;

					if (address < offset || address >= offset + 32*1024) {
                    c[IDX_MEPC] = pc;
                    c[IDX_MCAUSE] = 7; // Store access fault
                    c[IDX_MTVAL] = address;
                    fprintf(output, ">exception:store_fault                cause=0x%08x,epc=0x%08x,tval=0x%08x\n", 
                            c[IDX_MCAUSE], c[IDX_MEPC], c[IDX_MTVAL]);
                    pc = c[IDX_MTVEC];
                    continue;
                	}

					mem[index]     = (data & 0x000000FF);
					mem[index + 1] = (data & 0x0000FF00) >> 8;
					mem[index + 2] = (data & 0x00FF0000) >> 16;
					mem[index + 3] = (data & 0xFF000000) >> 24;
					
					fprintf(output, "0x%08x:sw     %s,0x%03x(%s)\t  mem[0x%08x]=0x%08x\n", pc, x_label[uimm], imms, x_label[rs1], address, data);
				}
				break;
			
			// U-Type (0010111)	
			case 0b0010111:

			// auipc (U-Type)
				data = pc + immu;
				
				fprintf(output, "0x%08x:auipc  %s,0x%05x          %s=0x%08x+0x%05x000=0x%08x\n", pc, x_label[rd], immu >> 12, x_label[rd], pc, immu >> 12, data);
				
				if (rd != 0) x[rd] = data;

				break;

			// U-Type (0110111)	
			case 0b0110111:
			
			//lui (U-Type)
				data = immu;
				
				fprintf(output, "0x%08x:lui    %s,0x%05x          %s=0x%05x000\n", pc, x_label[rd], immu >> 12, x_label[rd], data >> 12);
				
				if (rd != 0) x[rd] = data;

				break;
			
			// B-Type (1100011)
			case 0b1100011:
				int32_t rs1_s = (int32_t)x[rs1];
				int32_t rs2_s = (int32_t)x[uimm];


				simm = (immb >> 11) ? (0xFFFFF000 | immb) : immb;

			// beq (B-Type)
				if(funct3 == 0b000){
					int cond = (x[rs1] == x[uimm]) ? 1 : 0;

					if(cond == 1){
						address = pc + (simm << 1);
					}else{
						address = pc + 4;
					}
					
					fprintf(output, "0x%08x:beq\t  %s,%s,0x%03x\t      (0x%08x==0x%08x)=%u->pc=0x%08x\n", pc, x_label[rs1], x_label[uimm], immb, rs1_s, rs2_s, cond, address);					
					pc = address - 4;
				}

			// bne (B-Type)
				if(funct3 == 0b001){
					
					int cond = (x[rs1] != x[uimm]) ? 1 : 0;
					
					if(cond == 1){ 
						address = pc + (simm << 1);
					}else{
						address = pc + 4;
					}
					
					fprintf(output, "0x%08x:bne\t  %s,%s,0x%03x\t      (0x%08x!=0x%08x)=%u->pc=0x%08x\n", pc, x_label[rs1], x_label[uimm], immb, x[rs1], x[uimm], cond, address);
					pc = address - 4;
				}

			// blt (B-Type)
				if(funct3 == 0b100){
					int cond = (rs1_s < rs2_s) ? 1 : 0;
					
					if(cond == 1) {
						address = pc + (simm << 1);
					}else{
						address = pc + 4;
					}
			
					fprintf(output, "0x%08x:blt\t  %s,%s,0x%03x\t      (0x%08x<0x%08x)=%u->pc=0x%08x\n", pc, x_label[rs1], x_label[uimm], immb, rs1_s, rs2_s, cond, address);
					pc = address - 4;
				}

			// bltu (B-Type)
				if(funct3 == 0b110){
					int cond = (x[rs1] < x[uimm]) ? 1 : 0;
					
					if(cond == 1){
						address = pc + (simm << 1);
					}else{
						address = pc + 4;
					}
					
					fprintf(output, "0x%08x:bltu  %s,%s,0x%03x\t     (0x%08x<0x%08x)=%u->pc=0x%08x\n", pc, x_label[rs1], x_label[uimm], immb, x[rs1], x[uimm], cond, address);					
					pc = address - 4;
				}

			// bge (B-Type)
				if(funct3 == 0b101){
					int cond = (rs1_s >= rs2_s) ? 1 : 0;
					
					if(cond == 1){
						address = pc + (simm << 1);
					}else{
						address = pc + 4;
					}
					
					fprintf(output, "0x%08x:bge\t  %s,%s,0x%03x\t       (0x%08x>=0x%08x)=%u->pc=0x%08x\n", pc, x_label[rs1], x_label[uimm], immb, rs1_s, rs2_s, cond, address);
					pc = address - 4;
				}
			
			// bgeu (B-Type)
				if(funct3 == 0b111){
					int cond = (x[rs1] >= x[uimm]) ? 1 : 0;
					
					if(cond == 1){
						address = pc + (simm << 1);
					}else{
						address = pc + 4;
					}
					
					fprintf(output, "0x%08x:bgeu  %s,%s,0x%03x          (0x%08x>=0x%08x)=%u->pc=0x%08x\n", pc, x_label[rs1], x_label[uimm], immb, x[rs1], x[uimm], cond, address);					
					pc = address - 4;
				}

				break;
			
			// J type (1101111)
			case 0b1101111:
			
			// jal (J-Type)

				// Performing sign extension in immediate field
				//const uint32_t simm = (imm20 >> 20) ? (0xFFF00000) : (imm20);
				simm = (imm20 >> 19) ? (0xFFF00000 | imm20) : (imm20);
				
				// Calculating operation address (endereco de destino do salto)
				address = pc + (simm << 1);
				
				// Outputting instruction to console
				fprintf(output,"0x%08x:jal    %s,0x%05x\t\t  pc=0x%08x,%s=0x%08x\n", pc, x_label[rd], imm20, address, x_label[rd], pc + 4);
				
				//marcar onde parou
				// Updating register if not x[0] (zero)
				if(rd != 0) x[rd] = pc + 4;
				
				// Setting next pc minus 4
				pc = address - 4;
				// Breaking case
				break;
			
			//I-Type (1100111)			
			case 0b1100111:
			
			//jalr (I-Type)
				
				simm = (imm >> 11) ? (0xFFFFF000 | imm) : imm;
				address = x[rs1] + simm;
				fprintf(output,"0x%08x:jalr   %s,%s,0x%03x\t\t  pc=0x%08x+0x%08x,%s=0x%08x\n", pc, x_label[rd], x_label[rs1], imm, address, simm, x_label[rd], pc + 4);
				if(rd != 0) x[rd] = pc + 4;
				pc = address - 4;
				
				break;

			// I type (1110011)
			case 0b1110011:
				
				const uint16_t csr = instruction >> 20; 
			
				// ebreak (funct3 == 000 and imm == 1)
				if(funct3 == 0b000) {
					if(imm == 1){
					// Outputting instruction to console
					fprintf(output,"0x%08x:ebreak\n", pc);
					
					// Retrieving previous and next instructions
					
					// Halting condition
            		run = 0;}
					
					//ecall
					else if(imm == 0){
						fprintf(output, "0x%08x:ecall\n", pc);
                        c[IDX_MEPC] = pc;
                        c[IDX_MCAUSE] = 11; 
                        c[IDX_MTVAL] = 0;
                        fprintf(output, ">exception:environment_call           cause=0x%08x,epc=0x%08x,tval=0x%08x\n", 
                                c[IDX_MCAUSE], c[IDX_MEPC], c[IDX_MTVAL]);
                        pc = c[IDX_MTVEC];
                        continue;
					} 
					//mret
					else if(imm == 0x302){
						fprintf(output, "0x%08x:mret                  pc=0x%08x\n", pc, c[IDX_MEPC]);
                        pc = c[IDX_MEPC] - 4; 
                        break;
					}
					
				}

				//csrrw
				if(funct3 == 0b001){
					int idx = csr_to_index(csr);
						if(idx != -1){
							data = c[idx];     
							c[idx] = x[rs1];   
						// 	fprintf(output,"0x%08x:csrrw    %s,%s,%s\t  %s=%s=0x%08x,%s=%s=0x%08x\n", pc, x_label[rd], csr_label[csr], x_label[rs1], x_label[rd], csr_label[csr], c[csr], csr_label[csr], x_label[rs1], data);
							fprintf(output,"0x%08x:csrrw    %s,%s,%s\t  %s=%s=0x%08x,%s=%s=0x%08x\n", pc, x_label[rd], csr_label[idx], x_label[rs1], x_label[rd], csr_label[idx], data, csr_label[idx], x_label[rs1],c[idx]);
							if(rd != 0) x[rd] = data; 
						}
				}

				//csrrs
				if(funct3 == 0b010){
					int idx = csr_to_index(csr);
					uint32_t old_csr = c[idx];     
					uint32_t rs1_val = x[rs1];    
					data = old_csr;               
					c[idx] = old_csr | rs1_val;
					fprintf(output,"0x%08x:csrrs  %s,%s,%s     %s=%s=0x%08x, %s|=%s=0x%08x|0x%08x=0x%08x\n", pc, x_label[rd], csr_label[idx], x_label[rs1], x_label[rd], csr_label[idx], data, csr_label[idx], x_label[rs1],old_csr,rs1_val, c[idx]);
					if(rd != 0) x[rd] = data;
				}

				//csrrc
				if(funct3 == 0b011){
					int idx = csr_to_index(csr);
					uint32_t old_csr = c[idx];     
					uint32_t rs1_val = x[rs1];    
					data = old_csr;               
					c[idx] = old_csr & ~(rs1_val);
					fprintf(output,"0x%08x:csrrc  %s,%s,%s     %s=%s=0x%08x, %s&~=%s=0x%08x&~0x%08x=0x%08x\n", pc, x_label[rd], csr_label[idx], x_label[rs1], x_label[rd], csr_label[idx], data, csr_label[idx], x_label[rs1],old_csr,rs1_val, c[idx]);
					if(rd != 0) x[rd] = data;
				}

				
				// csrrwi
				if (funct3 == 0b101) {
					int idx = csr_to_index(csr);
					uint32_t old_csr = c[idx]; 
					uint32_t imm_val = imm; 

					x[rd] = old_csr;        
					c[idx] = imm_val;       
					fprintf(output,"0x%08x:csrrwi   %s,%s,%u    %s=%s=0x%08x,%s=%u=0x%08x\n", pc, x_label[rd], csr_label[idx], imm_val, x_label[rd], csr_label[idx], old_csr, csr_label[idx],imm_val, imm_val);
				}


				// csrrsi
				if (funct3 == 0b110) {
					int idx = csr_to_index(csr);
					uint32_t old_csr = c[idx]; 
					uint32_t imm_val = imm;

					x[rd] = old_csr;             
					c[idx] = old_csr | imm_val;  

					fprintf(output,"0x%08x:csrrsi %s,%s,%u     %s=%s=0x%08x,%s|=%u=0x%08x|0x%08x=0x%08x\n", pc, x_label[rd], csr_label[idx], imm_val,	x_label[rd], csr_label[idx], old_csr, csr_label[idx],imm_val, imm_val, old_csr, c[idx]);
				}

				// csrrci
				if (funct3 == 0b111) {
					int idx = csr_to_index(csr);
					uint32_t old_csr = c[idx]; 
					uint32_t imm_val = imm;

					x[rd] = old_csr;             
					c[idx] = old_csr & ~imm_val; 

					fprintf(output,"0x%08x:csrrci %s,%s,%u     %s=%s=0x%08x,%s&~=%u=0x%08x&~0x%08x=0x%08x\n",	pc,	x_label[rd], csr_label[idx], imm_val, x_label[rd], csr_label[idx], old_csr,	csr_label[idx],imm_val, imm_val, old_csr, c[idx]);
				}

				// Breaking case
				break;

			// Unknown
			default:
				/*
				// Outputting error message
				fprintf(output, "error: unknown instruction opcode at pc = 0x%08x\n", pc);

				// Halting simulation
				run = 0;*/
				c[IDX_MEPC] = pc;
                c[IDX_MCAUSE] = 2; // Illegal instruction
                c[IDX_MTVAL] = instruction;
                fprintf(output, ">exception:illegal_instruction        cause=0x%08x,epc=0x%08x,tval=0x%08x\n", 
                        c[IDX_MCAUSE], c[IDX_MEPC], c[IDX_MTVAL]);
                pc = c[IDX_MTVEC];
                continue;
			
		}
		// Incrementing pc by 4
		pc = pc + 4;
	}
	// Closing input and output files
	fclose(input);
	fclose(output);
	// fclose(terminal_in);
	// fclose(terminal_out);

	// Returning success status
	return 0;
	 }

