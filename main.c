#include "functions.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#define kolvo_simvolov 256


int main(int argc, char *argv[])
//cmake-build-debug\kms_me.exe encode input.txt output.txt proverka.txt chastota dlina cod koef
//cmake-build-debug\kms_me.exe decode output.txt input.txt proverka.txt chastota dlina cod koef
{
	if (argc < 5)
	{                                                         //если меньше пяти аргументов cmake-build-debug\kms_me.exe encode input.txt output.txt proverka.txt - бан на сервере за читы и неуважение администрации
		fprintf(stderr, "Дай параметры нормальные.\n");
		return 1;
	}
	// Порядок первых аргументов важен
	const char *resim = argv[1];
	const char *input_file = argv[2];
	const char *output_file = argv[3];
	const char *proverka_file = argv[4];

	int encode_true = strcmp(resim, "encode");
	int decode_true = strcmp(resim, "decode");
	int chastota_true = 1;												// 1 - значит не реализуем
	int dlina_true = 1;
	int cod_true = 1;
	int koef_true = 1;
    for (int i = 5; i < argc; i++)
    {
        if (strcmp(argv[i], "chastota") == 0)
        {
        	chastota_true = 0;
        }
        if (strcmp(argv[i], "dlina") == 0)
        {
            dlina_true = 0;
        }
        if (strcmp(argv[i], "cod") == 0)
        {
            cod_true = 0;
        }
    	if (strcmp(argv[i], "koef") == 0)
    	{
    		koef_true = 0;
		}
    }

	int pystota_v_dushe = is_file_empty(input_file);					// Проверка на пустой файл - сжатие его не имеет смысла
	if (pystota_v_dushe == -1)
	{
		fprintf(stderr, "Файл %s не открылся.\n", input_file);
		return 1;
	}
	if (pystota_v_dushe == 0)
	{
		fprintf(stderr, "Файл %s пустой.\n", input_file);
		return 1;
	}


	if (encode_true == 0)
	{
		uint64_t chastota[kolvo_simvolov];
		uint64_t total = count_chastot(input_file, chastota);			// Счет частот в файле + обработка ошибок, избыточная
		if (total == UINT64_MAX)
		{
			fprintf(stderr, "Что-то не так с параметрами функции. count_chastot.\n");
			return 1;
		}
		if (total == UINT64_MAX - 1)
		{
			fprintf(stderr, "Файл %s не открылся. count_chastot.\n", input_file);
			return 1;
		}


		usel min_heap[kolvo_simvolov];
		int heap_size = init_min_heap(min_heap, chastota);				// heap_size = число уникальных символов, создание минимальной кучи листьев + избыточная обработка ошибок
		if (heap_size == -1)
		{
			fprintf(stderr, "Что-то не так с параметрами функции. init_min_heap.\n");
			return 1;
		}
		if (heap_size == 0)
		{
			fprintf(stderr, "Файл %s пуст, ты че архивировать хочешь?\n", input_file);
			return 1;
		}
		if (heap_size > 1)
		{
			sort_leaves(min_heap, heap_size);							// начальная сортировка
		}

		while (heap_size > 1)
		{
			usel vusel = create_internal_node(min_heap[0], min_heap[1]);		// Новый узел не лист
			heap_size = sort_heap(min_heap, heap_size, vusel);							// Добавляем новый узел + уменьшаем размер кучи на 1
		}
		uint64_t total_encode = encode_file(input_file, output_file, &min_heap[0], chastota);	// Зашифровка + куча ошибок
		if (total_encode == UINT64_MAX)
		{
			fprintf(stderr, "Файл %s не открылся. encode_file.\n", input_file);
			return 1;
		}
		if (total_encode == UINT64_MAX - 1)
		{
			fprintf(stderr, "Файл %s не открылся. encode_file.\n", output_file);
			return 1;
		}
		if (total_encode == UINT64_MAX - 2)
		{
			fprintf(stderr, "Что-то не так при генерации кодов, значит, что-то не так случилось при генерации древа. encode_file.\n");
			return 1;
		}


		uint64_t chastota_new[kolvo_simvolov];													// Абсолютно заново развлекаемся с файлом проверки

		uint64_t kolvo_decode_simvolov = read_chastota_table(output_file, chastota_new);		// Считываем таблицу частот и закодированного файла + обработка кучи ошибок
		if (kolvo_decode_simvolov == UINT64_MAX)
		{
			fprintf(stderr, "Что-то не так с параметрами функции. read_frequency_table.\n");
			return 1;
		}
		if (kolvo_decode_simvolov == UINT64_MAX - 1)
		{
			fprintf(stderr, "Файл %s не открылся(что очень странно). read_frequency_table.\n", output_file);
			return 1;
		}
		if (kolvo_decode_simvolov == UINT64_MAX - 2)
		{
			fprintf(stderr, "В файле %s что-то случилось с метаданными, не считалась первая цифра в таблице частот. read_frequency_table.\n", output_file);
			return 1;
		}
		if (kolvo_decode_simvolov == UINT64_MAX - 3)
		{
			fprintf(stderr, "В файле %s что-то случилось с метаданными, неправильное общее количество символов(первая цифра) в таблице частот. read_frequency_table.\n", output_file);
			return 1;
		}
		if (kolvo_decode_simvolov == UINT64_MAX - 4)
		{
			fprintf(stderr, "В файле %s что-то случилось с метаданными, не считался код символа. read_frequency_table.\n", output_file);
			return 1;
		}
		if (kolvo_decode_simvolov == UINT64_MAX - 5)
		{
			fprintf(stderr, "В файле %s что-то случилось с метаданными, не считалась частота символа. read_frequency_table.\n", output_file);
			return 1;
		}
		if (kolvo_decode_simvolov == UINT64_MAX - 6)
		{
			fprintf(stderr, "В файле %s что-то случилось с метаданными, частота какого-то символа равна нулю. read_frequency_table.\n", output_file);
			return 1;
		}

		usel min_heap_new[kolvo_simvolov];
		int heap_size_new = init_min_heap(min_heap_new, chastota_new);							// heap_size_new = число уникальных символов, минимальная куча + обработка ошибок
		if (heap_size_new == -1)
		{
			fprintf(stderr, "Что-то не так с параметрами функции. init_min_heap, при заполнении %s.\n", proverka_file);
			return 1;
		}
		if (heap_size_new == 0)
		{
			fprintf(stderr, "Файл output.txt пуст, ты че архивировать хочешь?(я не представляю что случилось для такого). init_min_heap, при заполнении %s.\n", proverka_file);
			return 1;
		}

		if (heap_size_new > 1)
		{
			sort_leaves(min_heap_new, heap_size_new);											// начальная сортировка
		}

		while (heap_size_new > 1)
		{
			usel vusel_new = create_internal_node(min_heap_new[0], min_heap_new[1]);	// новый узел
			heap_size_new = sort_heap(min_heap_new, heap_size_new, vusel_new);					// новая куча
		}

		uint64_t total_new = decode_file(output_file, proverka_file, &min_heap_new[0], chastota_new);			// ура декодирование
		if (total_new == UINT64_MAX)
		{
			fprintf(stderr, "Что-то с параметрами функции. decode_file.\n");
			return 1;
		}
		if (total_new == UINT64_MAX - 1)
		{
			fprintf(stderr, "Файл %s не открылся. decode_file.\n", output_file);
			return 1;
		}
		if (total_new == UINT64_MAX - 2)
		{
			fprintf(stderr, "Файл %s не открылся. decode_file.\n", proverka_file);
			return 1;
		}
		if (total_new == UINT64_MAX - 3)
		{
			fprintf(stderr, "Что-то с метаданным в таблице в %s. decode_file.\n", output_file);
			return 1;
		}


		uint64_t position = compare_files_bitwise(input_file, proverka_file);			// ура сравнение
		if (position == UINT64_MAX)
		{
			fprintf(stderr, "Что-то не так с %s при проверке совпадения файлов(хз как вы этого добились). compare_files_bitwise.\n", input_file);
			return 1;
		}
		if (position == UINT64_MAX - 1)
		{
			fprintf(stderr, "Что-то не так с %s при проверке совпадения файлов(хз как вы этого добились). compare_files_bitwise.\n", proverka_file);
			return 1;
		}
		if (position == UINT64_MAX - 2)
		{
			fprintf(stderr, "Один файл закончился раньше другого. compare_files_bitwise.\n");
			return 1;
		}
		if (position == 0)
		{
			fprintf(stderr, "Файлы %s и %s совпали. compare_files_bitwise.\n", input_file, proverka_file);
		}
		if (position > 0 && position != UINT64_MAX && position != UINT64_MAX - 1 && position != UINT64_MAX - 2)
		{
			fprintf(stderr, "Файлы %s и %s различаются в позиции %llu, compare_files_bitwise.\n", input_file, proverka_file, position);
			return 1;
		}


		// Ура доп функции
		if (chastota_true == 0)
		{
			print_chastota(chastota);
		}
		if (dlina_true == 0)
		{
			char *codes[256] = {0};
			char buffer[256];
			int t = generate_codes(&min_heap[0], buffer, 0, codes);
			print_code_lengths((char **)codes);
		}
		if (cod_true == 0)
		{
			char *codes[256] = {0};
			char buffer[256];
			int t = generate_codes(&min_heap[0], buffer, 0, codes);
			print_huffman_codes(codes);
		}
		if (koef_true == 0)
		{
			float koef = get_file_size_ftell(input_file, output_file);
			fprintf(stderr, "Коэффициент сжатия: %f \n", koef);
		}
	}

	// я не хочу тратить еще 15 минут на написание комментариев абсолютно аналогичных encode
	if (decode_true == 0)
	{
		uint64_t chastota[kolvo_simvolov];

		uint64_t total = read_chastota_table(input_file, chastota);
		if (total == UINT64_MAX)
		{
			fprintf(stderr, "Что-то не так с параметрами функции. read_frequency_table.\n");
			return 1;
		}
		if (total == UINT64_MAX - 1)
		{
			fprintf(stderr, "Что-то с файлом %s. read_frequency_table.\n", input_file);
			return 1;
		}
		if (total == UINT64_MAX - 2)
		{
			fprintf(stderr, "В файле %s что-то случилось с метаданными, не считалась первая цифра в таблице частот. read_frequency_table.\n", input_file);
			return 1;
		}
		if (total == UINT64_MAX - 3)
		{
			fprintf(stderr, "В файле %s что-то случилось с метаданными, неправильное общее количество символов(первая цифра) в таблице частот. read_frequency_table.\n", input_file);
			return 1;
		}
		if (total == UINT64_MAX - 4)
		{
			fprintf(stderr, "В файле %s что-то случилось с метаданными, не считался код символа. read_frequency_table.\n", input_file);
			return 1;
		}
		if (total == UINT64_MAX - 5)
		{
			fprintf(stderr, "В файле %s что-то случилось с метаданными, не считалась частота символа. read_frequency_table.\n", input_file);
			return 1;
		}
		if (total == UINT64_MAX - 6)
		{
			fprintf(stderr, "В файле %s что-то случилось с метаданными, частота какого-то символа равна нулю. read_frequency_table.\n", input_file);
			return 1;
		}


		usel min_heap[kolvo_simvolov];
		int heap_size = init_min_heap(min_heap, chastota); // heap_size = число уникальных символов
		if (heap_size == -1)
		{
			fprintf(stderr, "Что-то не так с параметрами функции heap_size.\n");
			return 1;
		}

		sort_leaves(min_heap, heap_size); // начальная сортировка пузырьком

		while (heap_size > 1)
		{
			usel vusel_new = create_internal_node(min_heap[0], min_heap[1]);
			heap_size = sort_heap(min_heap, heap_size, vusel_new);
		}

		uint64_t total_decode = decode_file(input_file, output_file, &min_heap[0], chastota);
		if (total_decode == UINT64_MAX)
		{
			fprintf(stderr, "Что-то с с параметрами функции. decode_file.\n");
			return 1;
		}
		if (total_decode == UINT64_MAX - 1)
		{
			fprintf(stderr, "Что-то не так с файлом %s. decode_file.\n", input_file);
			return 1;
		}
		if (total_decode == UINT64_MAX - 2)
		{
			fprintf(stderr, "Что-то не так с файлом %s. decode_file.\n", output_file);
			return 1;
		}
		if (total_decode == UINT64_MAX - 3)
		{
			fprintf(stderr, "Что-то не так с метаданным в таблице, decode_file.\n");
			return 1;
		}



		uint64_t chastota_new[kolvo_simvolov];
		uint64_t kolvo_encode_simvolov = count_chastot(output_file, chastota_new);
		if (kolvo_encode_simvolov == UINT64_MAX)
		{
			fprintf(stderr, "Че то не так с параметрами функции. count_chastot при создании файла проверки.\n");
			return 1;
		}
		if (kolvo_encode_simvolov == UINT64_MAX - 1)
		{
			fprintf(stderr, "Файл %s не открылся. count_chastot при создании файла проверки.\n", output_file);
			return 1;
		}



		usel min_heap_new[kolvo_simvolov];
		int heap_size_new = init_min_heap(min_heap_new, chastota_new); // heap_size = число уникальных символов
		if (heap_size_new == -1 || heap_size_new == 0)
		{
			fprintf(stderr, "Что-то не так с параметрами функции. heap_size при создании файла проверки.\n");
			return 1;
		}

		if (heap_size_new > 1)
		{
			sort_leaves(min_heap, heap_size); // начальная сортировка пузырьком
		}

		while (heap_size_new > 1)
		{
			usel vusel = create_internal_node(min_heap_new[0], min_heap_new[1]);
			heap_size_new = sort_heap(min_heap_new, heap_size_new, vusel);
		}




		uint64_t total_new = encode_file(output_file, proverka_file, &min_heap_new[0], chastota_new);
		if (total_new == UINT64_MAX)
		{
			fprintf(stderr, "Файл %s не открылся. encode_file при создании файла проверки.\n", output_file);
			return 1;
		}
		if (total_new == UINT64_MAX - 1)
		{
			fprintf(stderr, "Файл %s не открылся. encode_file при создании файла проверки.\n", proverka_file);
			return 1;
		}
		if (total_new == UINT64_MAX - 2)
		{
			fprintf(stderr, "Что-то не так при генерации кодов, значит, что-то не так случилось при генерации древа. encode_file при создании файла проверки.\n");
			return 1;
		}


		uint64_t position = compare_files_bitwise(input_file, proverka_file);
		if (position == UINT64_MAX)
		{
			fprintf(stderr, "Что-то не так с %s при проверке совпадения файлов(хз как вы этого добились). compare_files_bitwise.\n", input_file);
			return 1;
		}
		if (position == UINT64_MAX - 1)
		{
			fprintf(stderr, "Что-то не так с %s при проверке совпадения файлов(хз как вы этого добились). compare_files_bitwise.\n", proverka_file);
			return 1;
		}
		if (position == UINT64_MAX - 2)
		{
			fprintf(stderr, "Один файл закончился раньше другого. compare_files_bitwise.\n");
			return 1;
		}
		if (position == 0)
		{
			fprintf(stderr, "Файлы %s и %s совпали. compare_files_bitwise.\n", input_file, proverka_file);
		}
		if (position > 0 && position != UINT64_MAX && position != UINT64_MAX - 1 && position != UINT64_MAX - 2)
		{
			fprintf(stderr, "Файлы %s и %s различаются в позиции %llu, compare_files_bitwise.\n", input_file, proverka_file, position);
			return 1;
		}

		if (chastota_true == 0)
		{
			print_chastota(chastota);
		}
		if (dlina_true == 0)
		{
			char *codes[256] = {0};
			char buffer[256];
			int t = generate_codes(&min_heap[0], buffer, 0, codes);
			print_code_lengths((char **)codes);
		}
		if (cod_true == 0)
		{
			char *codes[256] = {0};
			char buffer[256];
			int t = generate_codes(&min_heap[0], buffer, 0, codes);
			print_huffman_codes((char **)codes);
		}
		if (koef_true == 0)
		{
			float koef = get_file_size_ftell(input_file, output_file);
			fprintf(stderr, "Коэффициент сжатия: %f \n", koef);
		}
	}
}

