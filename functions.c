#include "functions.h"
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// Подсчет частот
uint64_t count_chastot(const char *input_file, uint64_t chastota[256])					// Путь к входному файлу и массив частот, возвращает кол-во символов(байтов)
{
	if (input_file == 0 || chastota == 0)
	{
		return UINT64_MAX;																// Один из параметров не задан или задан неправильно, обрабатывается ошибка уже в осн коде
	}

	FILE *file = fopen(input_file, "rb");
	if (file == 0)
	{
		return UINT64_MAX - 1;															// Файл не открылся
	}

	memset(chastota, 0, 256 * sizeof(uint64_t));								// Обнуление таблицы частот

	uint64_t total = 0;
	int byte;																			// int — чтобы корректно сравнивать с EOF

	while ((byte = fgetc(file)) != EOF)													// byte = символ в файле, если байт не равен EOF, то выполняем тело цикла
	{
		chastota[(unsigned char)byte]++;												// Добавляем к одному из 0-255 элементов +1
		total++;
	}

	fclose(file);
	return total;																		// Возвращаем кол-во символов
}

// Тип узла - узел или лист
int usel_type(const usel *usel)						// Передаем структуру узла
{
	if (usel == 0)
	{
		return -1;									// Ошибка, нарушение структуры
	}

	int has_left  = (usel->left  != 0);				// Есть ли левый потомок? 1 - Да, 0 - Нет
	int has_right = (usel->right != 0);				// Есть ли правый потомок? 1 - Да, 0 - Нет

	if (has_left == 1 && has_right == 1)			// Есть оба потомка - узел
	{
		return 0;
	}

	if (has_left == 0 && has_right == 0)			// Нет обоих потомков - лист
	{
		return 1;
	}

	return -1;										// Ошибка, только один потомок
}

// Возвращает структуру usel - лист
usel init_leaves(uint8_t symbol, uint64_t freq)				// symbol — байт (0–255), freq — его частота (>= 1).
{
	usel u;
	u.symbol = symbol;
	u.freq   = freq;
	u.left   = NULL;
	u.right  = NULL;
	return u;
}

// Создание минимальной кучи
int init_min_heap(usel min_heap[256], const uint64_t chastota[256])					// Массив для минимальной кучи, массив частот
{
	if (min_heap == 0 || chastota == 0)												// Ошибка: неверные аргументы
	{
		return -1;
	}

	int heap_size = 0;
	for (int i = 0; i < 256; i++)													// Проходим по всем 0-255 символам, если частота > 0, то создаем лист в куче + добавляем к размеру массива 1
	{
		if (chastota[i] > 0)
		{
			min_heap[heap_size] = init_leaves((uint8_t)i, chastota[i]);
			heap_size++;
		}
	}
	return heap_size;																// Возвращаем heap_size от 0 до 255
}

// Сортировка листьев
void sort_leaves(usel min_heap[256], int heap_size)
{
	for (int i = 0; i < heap_size - 1; i++)
	{
		for (int j = i + 1; j < heap_size; j++)
		{
			if (min_heap[i].freq > min_heap[j].freq)												// Сортировка по частоте
			{
				usel tmp = min_heap[i];
				min_heap[i] = min_heap[j];
				min_heap[j] = tmp;
			}
			if (min_heap[i].freq == min_heap[j].freq && min_heap[i].symbol > min_heap[j].symbol)	// Сортировка при равной частоте
			{
				usel tmp = min_heap[i];
				min_heap[i] = min_heap[j];
				min_heap[j] = tmp;
			}
		}
	}
}

// Добавляем к куче элемент + сохраняем свойство кучи
int sort_heap(usel min_heap[256], int heap_size, usel vusel)				// Мин куча, размер, узел из двух минимальных узлов
{
	for (int k = 2; k < heap_size; k++)
	{
		min_heap[k - 2] = min_heap[k];										// Сдвинули кучу с элементов от 2 до heap_size на позиции от 0 до heap_size - 2
	}
	usel empty = init_leaves(-1, -1);							// Создание "пустого узла" с отр. значениями, на всякий
	min_heap[heap_size - 1] = empty;
	min_heap[heap_size - 2] = empty;
	int i = 0;
	while (i < heap_size - 2 && min_heap[i].freq < vusel.freq)
	{
		i = i + 1;															// Ищем первую позицию i, где heap[i].freq > vusel.freq
	}																		// Все узлы, не являющиеся листьями, всегда добавляются максимально слева, а порядок кучи с листьями всегда определен => однозначность кодирования
	int pos = heap_size - 2;
	while (pos > i)
	{
		min_heap[pos] = min_heap[pos - 1];									// Сдвигаем элементы с конца до i на 1 вправо
		pos = pos - 1;
	}
	min_heap[i] = vusel;

	return heap_size - 1;													// Возвращает новый размер минимальной кучи heap_size - 1
}

// Создание узла из двух
usel create_internal_node(usel left, usel right)		// Два узла
{
	usel parent;
	parent.freq = left.freq + right.freq;
	parent.symbol = 0;									// не используется

	parent.left = malloc(sizeof(usel));			// Выделяем память для потомков
	parent.right = malloc(sizeof(usel));
	*(parent.left) = left;								// Тут вынужденное использование указателей
	*(parent.right) = right;

	return parent;
}

// Рекурсивно генерирует коды Хаффмана
int generate_codes(const usel *node, char *buffer, int depth, char *codes[256])					// Узел корня, массив-буфер, глубина рекурсии, массив-кодов Хаффмана
{
	if (node == 0)
	{
		return -10;																				// Если корень нулевой - все плохо
	}
	if (usel_type(node) == 1 && depth == 0)														// Случай одного вида символа в файле
	{
		buffer[depth] = '0';
		depth = 1;
	}
	if (usel_type(node) == 1) {
		buffer[depth] = '\0';
		codes[node->symbol] = strdup(buffer);
		return 0;
	}
	buffer[depth] = '0';																		// Левая и правая рекурсии
	generate_codes(node->left, buffer, depth + 1, codes);
	buffer[depth] = '1';
	generate_codes(node->right, buffer, depth + 1, codes);
}

// Принимает BitWriter по значению, возвращает обновлённую копию
BitWriter bit_write_val(BitWriter bw, int bit)						// Структура для побитного написания и бит 0/1
{
	if (bit != 0)
	{
		bw.byte = bw.byte | (1 << (7 - bw.bits));					// В bw в байте применяем ИЛИ - все разряды остаются такие же, кроме разряда 7 - bw.bits (если 7 - bw.bits = 2, то получается bw.byte | 100
	}																// Если bit = 0, то степень двойки умножается на 0 => ничего особо делать не надо
	bw.bits = bw.bits + 1;											// К колву бит + 1
	if (bw.bits == 8)
	{
		fwrite(&(bw.byte), sizeof(uint8_t), 1, bw.file);	// Пишем байт, обнуляем биты и байты
		bw.byte = 0;
		bw.bits = 0;
	}
	return bw;
}

// Дописывает неполный байт в конец и возвращает структуру (без изменений, но для единообразия)
BitWriter bit_flush_val(BitWriter bw)								// Структура для побитового написания
{
	if (bw.bits > 0)
	{
		fwrite(&(bw.byte), sizeof(uint8_t), 1, bw.file);	// Дописание последнего байта
	}																// Не сбрасываем поля — файл закрывается сразу после
	return bw;
}

// Функция encode
uint64_t encode_file(const char *input_path, const char *output_path, usel *root, const uint64_t chastota[256])			// Путь к инпуту, к оутпуту, к корню и к массиву частот
{
	FILE *in = fopen(input_path, "rb");									// Открытие файлов
	if (in == 0)
	{
		return UINT64_MAX;
	}
	FILE *out = fopen(output_path, "wb");									// Открытие файлов
	if (out == 0)
	{
		fclose(in);
		return UINT64_MAX - 1;
	}

	int symbol_count = 0;																// Запись метаданных
	for (int i = 0; i < 256; i = i + 1)
	{
		if (chastota[i] > 0)
		{
			symbol_count = symbol_count + 1;
		}
	}

	uint32_t sc = (uint32_t)symbol_count;												// Переводим кол-во символов в явный по байтам формат
	fwrite(&sc, sizeof(uint32_t), 1, out);

	for (int i = 0; i < 256; i = i + 1)
		{
		if (chastota[i] > 0)
		{
			uint8_t sym = (uint8_t)i;
			fwrite(&sym, sizeof(uint8_t), 1, out);
			fwrite(&chastota[i], sizeof(uint64_t), 1, out);
		}
	}

	char *codes[256] = {0};
	char buffer[256];
	int t = generate_codes(root, buffer, 0, codes);								// Генерация кодов Хаффмана
	if (t == -10)
	{
		fclose(in);
		fclose(out);
		return UINT64_MAX - 2;
	}

	BitWriter writer;																	// Инициализация побитового писателя
	writer.file = out;
	writer.byte = 0;
	writer.bits = 0;

	int byte;
	while ((byte = fgetc(in)) != EOF)													// Кодирование входного файла
	{
		char *code = codes[(unsigned char)byte];
		for (int i = 0; code[i] != '\0'; i = i + 1)
		{
			if (code[i] == '1')
			{
				writer = bit_write_val(writer, 1);
			}
			else
			{
				writer = bit_write_val(writer, 0);
			}
		}
	}

	writer = bit_flush_val(writer);														// Дописывание остатка битов

	fclose(in);
	fclose(out);
	return 1;
}

// Читает таблицу частот из сжатого файла (первые байты файла)
uint64_t read_chastota_table(const char *input_decode_path, uint64_t chastota[256])		// Путь к шифрованному файлу, массив частот
{
	if (input_decode_path == 0 || chastota == 0)
	{
		return UINT64_MAX;
	}

	FILE *file = fopen(input_decode_path, "rb");
	if (file == 0)
	{
		return UINT64_MAX - 1;
	}

	memset(chastota, 0, 256 * sizeof(uint64_t));								// Обнуляем таблицу частот

	uint32_t symbol_count = 0;
	size_t read = fread(&symbol_count, sizeof(uint32_t), 1, file);		// Читаем symbol_count (4 байта, uint32_t)
	if (read != 1)
	{
		fclose(file);
		return UINT64_MAX - 2;
	}

	if (symbol_count == 0 || symbol_count > 256)										// Проверка: число символов должно быть в [1, 256]
	{
		fclose(file);
		return UINT64_MAX - 3;
	}

	uint64_t total = 0;
	for (uint32_t i = 0; i < symbol_count; i = i + 1)
	{
		uint8_t symbol = 0;
		read = fread(&symbol, sizeof(uint8_t), 1, file);				// Читаем код символа (1 байт)
		if (read != 1)
		{
			fclose(file);
			return UINT64_MAX - 4;
		}

		uint64_t f = 0;
		read = fread(&f, sizeof(uint64_t), 1, file);					// Читаем частоту (8 байт, uint64_t)
		if (read != 1)
		{
			fclose(file);
			return UINT64_MAX - 5;
		}

		// Проверка: частота не может быть 0
		if (f == 0)
		{
			fclose(file);
			return UINT64_MAX - 6;
		}

		chastota[symbol] = f;															// Запись в таблицу
		total = total + f;
	}

	fclose(file);
	return total;																		// Возвращаем кол-во символов
}

// Функция decode
uint64_t decode_file(const char *input_decode_path, const char *output_path, usel *root, const uint64_t freq[256])	// Путь к зашифрованному файлу, к файлу в котором будет расшифровка, корню и массиву частот
{
	if (input_decode_path == 0|| output_path == 0 || root == 0 || freq == 0)
	{
		return UINT64_MAX;
	}

	uint64_t total_symbols = 0;
	for (int i = 0; i < 256; i++)
	{
		total_symbols = total_symbols + freq[i];							// Подсчет общего количества символов
	}

	FILE *in = fopen(input_decode_path, "rb");				// Открытие файлов
	if (in == 0)
	{
		return UINT64_MAX - 1;
	}
	FILE *out = fopen(output_path, "wb");
	if (out == 0)
	{
		fclose(in);
		return UINT64_MAX - 2;
	}

	uint32_t symbol_count = 0;
	if (fread(&symbol_count, sizeof(uint32_t), 1, in) != 1)
	{
		fclose(in);
		fclose(out);
		return UINT64_MAX - 3;
	}
	fseek(in, (long)symbol_count * 9, SEEK_CUR);				// Пропуск метаданных

	if (usel_type(root) == 1)												// Специальный случай: только один символ во всём файле
	{
		for (uint64_t i = 0; i < total_symbols; i++)
		{
			fputc(root->symbol, out);
		}
		fclose(in);
		fclose(out);
		return 1;
	}

	uint8_t current_byte = 0;												// Нынешний байт
	int bit_position = 0;													// 0-7, текущая позиция в байте
	uint64_t decoded_count = 0;												// Кол-во декодированных байт
	usel *node = root;

	while (decoded_count < total_symbols)
	{
		if (bit_position == 0)												// Если прочитали все биты из байта, читаем следующий
		{
			if (fread(&current_byte, 1, 1, in) != 1)		// Не прочитали - брейкаем цикл
			{
				break;
			}
		}

		// Извлекаем следующий бит
		int bit = (current_byte >> 7) & 1;									// (current_byte >> 7) - старший бит байта стал младшим, если он 1, то bit = 1, в прот случае 0
		current_byte = current_byte << 1;									// Сдвигаем весь байт на 1 влево
		bit_position = (bit_position + 1) % 8;								// Позиция бита внутри байта

		// Двигаемся по дереву Хаффмана
		if (bit == 0)
		{
			node = node->left;
		}
		if (bit == 1)
		{
			node = node->right;
		}
		if (node == 0)
		{
			break;															// Защита от поврежденного дерева
		}

		// Если достигли листа - записываем символ
		if (usel_type(node) == 1)
		{
			fputc(node->symbol, out);
			decoded_count++;
			node = root;
		}
	}

	fclose(in);
	fclose(out);

	return 1;
}

// Сравнение файлов
uint64_t compare_files_bitwise(const char *input_path, const char *proverka_path)		// Пути к файлам
{
    int byte1, byte2;
    uint64_t position = 1;

    // Открываем оба файла в бинарном режиме
	FILE *file1 = fopen(input_path, "rb");
	if (file1 == 0)
	{
		return UINT64_MAX;
	}
	FILE *file2 = fopen(proverka_path, "rb");
	if (file2 == 0)
	{
		fclose(file1);
		return UINT64_MAX - 1;
	}

    // Побайтовое сравнение
    while (1)
    {
        byte1 = fgetc(file1);
        byte2 = fgetc(file2);

        // Проверка на конец файла или ошибку чтения
        if (byte1 == EOF || byte2 == EOF)
        {
        	fclose(file1);
        	fclose(file2);
            // Если оба файла закончились одновременно - они идентичны
            if (byte1 == EOF && byte2 == EOF)
            {
            	return 0;
            }
            // Если один файл закончился раньше - они разные
            if (byte1 == EOF && byte2 != EOF)
            {
            	return UINT64_MAX - 2;
            }
        	if (byte1 != EOF && byte2 == EOF)
            {
        		return UINT64_MAX - 2;
            }
        }

        // Сравниваем текущие байты
        if (byte1 != byte2)
        {
        	return position;
        }
        position++;
    }
    return 0;
}

// Коэффициент сжатия
float get_file_size_ftell(const char* file1, const char* file2)
{
	FILE* file_ras = fopen(file1, "rb");  // Открываем в бинарном режиме для точности
	FILE* file_dva = fopen(file2, "rb");  // Открываем в бинарном режиме для точности

	// Перемещаемся в конец файла
	fseek(file_ras, 0, SEEK_END);
	fseek(file_dva, 0, SEEK_END);

	// Получаем текущую позицию (размер файла)
	long size_ras = ftell(file_ras);
	long size_dva = ftell(file_dva);
	float res = 100 * ((float)size_ras - (float)size_dva)/(float)size_ras;


	fclose(file_ras);
	fclose(file_dva);
	return res;
}

// Печать частот символов
void print_chastota(const uint64_t chastota[256])
{
	fprintf(stderr , "=== Таблица частот ===\n");
	for (int i = 0; i < 256; i = i + 1)
	{
		if (chastota[i] > 0)
		{
			if (i >= 32 && i <= 126) // Печатаем сам символ
			{
				printf("Символ '%c': %llu\n", i, (unsigned long long)chastota[i]);
			}
			else // печатаем код символа
			{
				printf("Символ '%i' %llu\n", i, (unsigned long long)chastota[i]);
			}
		}
	}
	printf("\n");
}

// Печать длин кодов символов
void print_code_lengths(char *codes[256]) // Передавать надо ** тк иначе не посчитать длины, то есть массив указателей на указатели в начало строк кодов Хаффмана
{
	printf("=== Длины кодов Хаффмана ===\n");
	for (int i = 0; i < 256; i = i + 1)
	{
		if (codes[i] != 0)
		{
			int len = 0;
			while (codes[i][len] != '\0')
			{
				len = len + 1;
			}
			if (i >= 32 && i <= 126)
			{
				printf("Символ '%c': длина = %d\n", i, len);
			}
			else
			{
				printf("Символ '%i': длина = %d\n", i, len);
			}
		}
	}
	printf("\n");
}

// Печать кодов символов
void print_huffman_codes(char *codes[256])
{
	printf("=== Коды Хаффмана ===\n");
	for (int i = 0; i < 256; i = i + 1)
	{
		if (codes[i] != 0)
		{
			if (i >= 32 && i <= 126)
			{
				printf("Символ '%c': %s\n", i, codes[i]);
			}
			else
			{
				printf("Символ '%i': %s\n", i, codes[i]);
			}
		}
	}
	printf("\n");
}

// Проверка на пустой файл
int is_file_empty(const char *input_file)
{
	FILE *file = fopen(input_file, "r");
	if (file == 0)
	{
		return -1;
	}
	fseek(file, 0, SEEK_END);	// Переход в конец файла
	uint64_t size = ftell(file);			// Размер получаем
	if (size == 0)
	{
		fclose(file);
		return 0;
	}

	fclose(file);
	return 1;
}