struct vertex {
	float4 pos : SV_POSITION;
	float4 col : COL;
};

vertex vs_main(uint vid : SV_VERTEXID)
{ 
    vertex output = {
		float4(vid * 0.5f, vid & 1, 1, 1.5f) - 0.5f,
		float4(vid == 0, vid == 1, vid == 2, 1)
	};
    return output;
}

float4 ps_main(vertex input) : SV_TARGET 
{ 
    return input.col;
}
