/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: valmoral <valmoral@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/06 17:25:41 by valmoral          #+#    #+#             */
/*   Updated: 2026/12/02 16:26:18 by valmoral         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	cleanup_partial(t_data *data, int count)
{
	int	i;

	i = 0;
	while (i < count)
	{
		pthread_mutex_destroy(&data->coders[i].coder_mutex);
		pthread_mutex_destroy(&data->dongles[i].mutex);
		pthread_cond_destroy(&data->dongles[i].cond);
		free(data->dongles[i].heap.requests);
		i++;
	}
	pthread_mutex_destroy(&data->print_mutex);
	pthread_mutex_destroy(&data->stop_mutex);
	free(data->dongles);
	free(data->coders);
}

static int	init_node_sync(t_dongle *dongle, t_coder *coder)
{
	if (pthread_mutex_init(&dongle->mutex, NULL) != 0)
		return (1);
	if (pthread_cond_init(&dongle->cond, NULL) != 0)
		return (pthread_mutex_destroy(&dongle->mutex), 1);
	if (pthread_mutex_init(&coder->coder_mutex, NULL) != 0)
		return (pthread_cond_destroy(&dongle->cond),
			pthread_mutex_destroy(&dongle->mutex), 1);
	return (0);
}

static int	init_node(t_data *data, int i)
{
	data->dongles[i].id = i + 1;
	data->dongles[i].status = STATUS_AVAILABLE;
	data->dongles[i].last_release_time = 0;
	data->dongles[i].heap.max_size = data->params.number_of_coders;
	data->dongles[i].heap.size = 0;
	data->dongles[i].heap.requests = malloc(
			data->params.number_of_coders * sizeof(t_request));
	if (!data->dongles[i].heap.requests)
		return (1);
	if (init_node_sync(&data->dongles[i], &data->coders[i]) != 0)
		return (free(data->dongles[i].heap.requests), 1);
	data->coders[i].id = i + 1;
	data->coders[i].params = &data->params;
	data->coders[i].left_dongle = &data->dongles[i];
	data->coders[i].right_dongle = &data->dongles[
		(i + 1) % data->params.number_of_coders];
	data->coders[i].compile_counter = 0;
	data->coders[i].print_mutex = &data->print_mutex;
	data->coders[i].stop_flag = &data->stop_flag;
	data->coders[i].stop_mutex = &data->stop_mutex;
	return (0);
}

static int	init_data(t_data *data)
{
	int	i;

	if (pthread_mutex_init(&data->print_mutex, NULL) != 0)
		return (1);
	if (pthread_mutex_init(&data->stop_mutex, NULL) != 0)
		return (pthread_mutex_destroy(&data->print_mutex), 1);
	data->stop_flag = 0;
	data->dongles = malloc(data->params.number_of_coders * sizeof(t_dongle));
	data->coders = malloc(data->params.number_of_coders * sizeof(t_coder));
	if (!data->dongles || !data->coders)
		return (cleanup_partial(data, 0), 1);
	i = -1;
	while (++i < data->params.number_of_coders)
		if (init_node(data, i) != 0)
			return (cleanup_partial(data, i), 1);
	return (0);
}

int	main(int argc, char **argv)
{
	t_data	data;
	int		status;

	if (argc != 9)
	{
		printf("Error: 9 arguments needed!\n");
		if (argv[1] && (!(strcmp(argv[1], "usage")) || !(strcmp(argv[1], "-h"))
				|| !(strcmp(argv[1], "help")) || !(strcmp(argv[1], "wtf"))))
			printf("Usage: ./codexion [number_of_coders] [time_to_burnout] "
				"[time_to_compile] [time_to_debug] [time_to_refactor] "
				"[number_of_compiles] [dongle_cooldown] [scheduler]\n");
		return (1);
	}
	if (parse_params(&data.params, argv) == 1)
		return (1);
	if (init_data(&data) == 1)
		return (1);
	status = run_simulation(&data);
	clean_data(&data);
	return (status);
}
